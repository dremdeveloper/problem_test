/* 줄 단위 텍스트 비교기:  ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 상대 파일에 없는 줄은 공통 줄이 될 수 없으므로 미리 뺀다.
 * 3. 앞뒤의 같은 줄을 잘라 낸 뒤 가운데 지점을 찾아 반으로 나눈다(히르쉬버그).
 *    LCS 표의 한 행은 '이웃한 칸의 차이(0 또는 1)'만 비트로 저장해 64칸씩 계산한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t size;
    int lines;
    size_t *start; /* 줄의 시작 위치 */
    int *len;      /* LF를 뺀 길이 */
    int *id;       /* 내용이 같으면 같은 번호 */
    char *keep;    /* 공통 줄이면 1 */
} File;

static void *xmalloc(size_t size) {
    void *p = malloc(size ? size : 1);
    if (p == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(2);
    }
    return p;
}

static void read_file(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        exit(2);
    }
    size_t cap = 1 << 16;
    if (fseek(fp, 0, SEEK_END) == 0) {
        long size = ftell(fp);
        if (size >= 0) cap = (size_t)size + 1;
        rewind(fp);
    }
    f->data = xmalloc(cap);
    f->size = 0;
    size_t got;
    while ((got = fread(f->data + f->size, 1, cap - f->size, fp)) > 0) {
        f->size += got;
        if (f->size == cap) {
            cap *= 2;
            char *bigger = realloc(f->data, cap);
            if (bigger == NULL) {
                fprintf(stderr, "메모리 부족\n");
                exit(2);
            }
            f->data = bigger;
        }
    }
    if (ferror(fp)) {
        perror(path);
        exit(2);
    }
    fclose(fp);

    int lines = 0;
    for (size_t i = 0; i < f->size; i++) lines += f->data[i] == '\n';
    if (f->size > 0 && f->data[f->size - 1] != '\n') lines++;
    f->lines = lines;
    f->start = xmalloc((size_t)lines * sizeof *f->start);
    f->len = xmalloc((size_t)lines * sizeof *f->len);
    f->id = xmalloc((size_t)lines * sizeof *f->id);
    f->keep = xmalloc((size_t)lines);
    memset(f->keep, 0, (size_t)lines);

    size_t pos = 0;
    for (int i = 0; i < lines; i++) {
        size_t end = pos;
        while (end < f->size && f->data[end] != '\n') end++;
        f->start[i] = pos;
        f->len[i] = (int)(end - pos);
        pos = end + 1;
    }
}

/* ---- 줄 번호 붙이기 ---- */
typedef struct {
    uint64_t hash;
    const char *text;
    int len;
    int next;
} Entry;

static Entry *entries;
static int entry_count = 0;
static int *buckets;
static size_t bucket_mask;

static int line_id(const char *text, int len) {
    uint64_t h = 1469598103934665603ULL;
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)text[i];
        h *= 1099511628211ULL;
    }
    size_t b = (size_t)(h ^ (h >> 32)) & bucket_mask;
    for (int e = buckets[b]; e >= 0; e = entries[e].next) {
        if (entries[e].hash == h && entries[e].len == len &&
            memcmp(entries[e].text, text, (size_t)len) == 0)
            return e;
    }
    Entry *n = &entries[entry_count];
    n->hash = h;
    n->text = text;
    n->len = len;
    n->next = buckets[b];
    buckets[b] = entry_count;
    return entry_count++;
}

static void number_lines(File *a, File *b) {
    size_t total = (size_t)a->lines + (size_t)b->lines;
    size_t size = 16;
    while (size < total * 2) size *= 2;
    bucket_mask = size - 1;
    buckets = xmalloc(size * sizeof *buckets);
    for (size_t i = 0; i < size; i++) buckets[i] = -1;
    entries = xmalloc(total * sizeof *entries);
    for (int i = 0; i < a->lines; i++) a->id[i] = line_id(a->data + a->start[i], a->len[i]);
    for (int i = 0; i < b->lines; i++) b->id[i] = line_id(b->data + b->start[i], b->len[i]);
    free(buckets);
    free(entries);
}

/* ---- 최장 공통 부분 수열 ---- */
static int *seq_a, *seq_b;   /* 상대 파일에도 있는 줄의 번호만 모은 것 */
static int *line_a, *line_b; /* 그 줄이 원래 몇 번째 줄인지 */
static char *keep_a, *keep_b;

static int *head, *occ, *slot;   /* 번호별: 마지막 위치, 나온 횟수, 미리 만든 비트열 */
static int *prev_pos;            /* 같은 번호의 앞 위치 */
static uint64_t *row, *mask, *pool;
static int *from_front, *from_back;

/* out[j] = LCS(a 전체, b의 앞 j개), 0 <= j <= n.
 * backward이면 a와 b를 모두 뒤에서부터 읽는다(b의 뒤 j개). */
static void lcs_row(const int *a, int m, const int *b, int n, int backward, int *out) {
    int words = (n + 63) / 64;
    for (int j = 0; j < n; j++) {
        int id = backward ? b[n - 1 - j] : b[j];
        prev_pos[j] = head[id];
        head[id] = j;
        occ[id]++;
    }
    /* 자주 나오는 번호는 비트열을 미리 만든다. occ > words인 번호는 64개 미만이다. */
    int slots = 0;
    for (int j = 0; j < n; j++) {
        int id = b[j];
        if (occ[id] <= words || slot[id] >= 0) continue;
        uint64_t *bits = pool + (size_t)slots * (size_t)words;
        memset(bits, 0, (size_t)words * sizeof *bits);
        for (int p = head[id]; p >= 0; p = prev_pos[p]) bits[p >> 6] |= (uint64_t)1 << (p & 63);
        slot[id] = slots++;
    }

    for (int w = 0; w < words; w++) row[w] = ~(uint64_t)0;
    memset(mask, 0, (size_t)words * sizeof *mask);
    for (int i = 0; i < m; i++) {
        int id = backward ? a[m - 1 - i] : a[i];
        if (head[id] < 0) continue;
        const uint64_t *bits = mask;
        if (slot[id] >= 0) {
            bits = pool + (size_t)slot[id] * (size_t)words;
        } else {
            for (int p = head[id]; p >= 0; p = prev_pos[p]) mask[p >> 6] |= (uint64_t)1 << (p & 63);
        }
        uint64_t carry = 0;
        for (int w = 0; w < words; w++) {
            uint64_t v = row[w];
            uint64_t hit = v & bits[w];
            uint64_t s = v + hit;
            uint64_t c = s < v;
            uint64_t t = s + carry;
            c |= t < s;
            row[w] = t | (v & ~bits[w]);
            carry = c;
        }
        if (slot[id] < 0)
            for (int p = head[id]; p >= 0; p = prev_pos[p]) mask[p >> 6] = 0;
    }

    /* 0인 비트가 'LCS가 1 늘어나는 칸'이다 */
    out[0] = 0;
    for (int j = 0; j < n; j++) out[j + 1] = out[j] + (int)(1 ^ ((row[j >> 6] >> (j & 63)) & 1));

    for (int j = 0; j < n; j++) {
        head[b[j]] = -1;
        occ[b[j]] = 0;
        slot[b[j]] = -1;
    }
}

static void mark(int i, int j) {
    keep_a[line_a[i]] = 1;
    keep_b[line_b[j]] = 1;
}

/* seq_a[al..ar)와 seq_b[bl..br)의 공통 줄을 표시한다. 재귀 깊이는 log2(줄 수) 정도 */
static void solve(int al, int ar, int bl, int br) {
    while (al < ar && bl < br && seq_a[al] == seq_b[bl]) {
        mark(al, bl);
        al++;
        bl++;
    }
    while (al < ar && bl < br && seq_a[ar - 1] == seq_b[br - 1]) {
        ar--;
        br--;
        mark(ar, br);
    }
    int m = ar - al, n = br - bl;
    if (m == 0 || n == 0) return;
    if (m == 1) {
        for (int j = bl; j < br; j++) {
            if (seq_a[al] == seq_b[j]) {
                mark(al, j);
                return;
            }
        }
        return;
    }
    int half = m / 2;
    lcs_row(seq_a + al, half, seq_b + bl, n, 0, from_front);
    lcs_row(seq_a + al + half, m - half, seq_b + bl, n, 1, from_back);
    int best = -1, cut = 0;
    for (int j = 0; j <= n; j++) {
        int sum = from_front[j] + from_back[n - j];
        if (sum > best) {
            best = sum;
            cut = j;
        }
    }
    solve(al, al + half, bl, bl + cut);
    solve(al + half, ar, bl + cut, br);
}

static int *filled(size_t count, int value) {
    int *p = xmalloc(count * sizeof *p);
    for (size_t i = 0; i < count; i++) p[i] = value;
    return p;
}

/* f의 줄 가운데 other에도 있는 줄만 모은다 */
static int collect(const File *f, const File *other, int **seq, int **line) {
    char *seen = xmalloc((size_t)entry_count);
    memset(seen, 0, (size_t)entry_count);
    for (int i = 0; i < other->lines; i++) seen[other->id[i]] = 1;
    *seq = xmalloc((size_t)f->lines * sizeof **seq);
    *line = xmalloc((size_t)f->lines * sizeof **line);
    int n = 0;
    for (int i = 0; i < f->lines; i++) {
        if (!seen[f->id[i]]) continue;
        (*seq)[n] = f->id[i];
        (*line)[n] = i;
        n++;
    }
    free(seen);
    return n;
}

static void find_common(File *a, File *b) {
    int m = collect(a, b, &seq_a, &line_a);
    int n = collect(b, a, &seq_b, &line_b);
    size_t words = ((size_t)n + 63) / 64;
    keep_a = a->keep;
    keep_b = b->keep;
    head = filled((size_t)entry_count, -1);
    occ = filled((size_t)entry_count, 0);
    slot = filled((size_t)entry_count, -1);
    prev_pos = xmalloc((size_t)n * sizeof *prev_pos);
    row = xmalloc(words * sizeof *row);
    mask = xmalloc(words * sizeof *mask);
    pool = xmalloc(64 * words * sizeof *pool);
    from_front = xmalloc(((size_t)n + 1) * sizeof *from_front);
    from_back = xmalloc(((size_t)n + 1) * sizeof *from_back);
    solve(0, m, 0, n);
}

static void print_line(char sign, const File *f, int i) {
    putchar(sign);
    fwrite(f->data + f->start[i], 1, (size_t)f->len[i], stdout);
    putchar('\n');
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    File a, b;
    read_file(argv[1], &a);
    read_file(argv[2], &b);
    number_lines(&a, &b);
    find_common(&a, &b);

    int i = 0, j = 0;
    while (i < a.lines || j < b.lines) {
        if (i < a.lines && !a.keep[i]) {
            print_line('-', &a, i++);
        } else if (j < b.lines && !b.keep[j]) {
            print_line('+', &b, j++);
        } else {
            print_line(' ', &a, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) {
        perror("출력");
        return 2;
    }
    return 0;
}
