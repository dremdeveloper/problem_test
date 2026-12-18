/* 프로젝트 17: 줄 단위 텍스트 비교기
 *   ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같아도 내용을 다시 비교).
 * 2. 앞뒤의 같은 줄을 잘라 내고, 옛 파일을 반으로 나눠 최장 공통 부분 수열이
 *    지나가는 새 파일의 지점을 찾은 다음 양쪽을 재귀로 푼다(히르시버그 방법).
 * 3. 표의 한 줄은 비트로 저장한다. 이웃한 두 칸의 차이는 0 아니면 1이므로
 *    한 칸에 1비트면 되고, 64칸을 한 번에 계산한다. 비트가 0이면 그 칸에서 1 늘어난다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FREQUENT 256 /* 새 파일에 이만큼 자주 나오는 줄은 위치 비트를 미리 만들어 둔다 */

typedef struct {
    char *buf;
    const char **line;
    int *len;
    int n;
} File;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t size) {
    void *p = malloc(size ? size : 1);
    if (p == NULL) die("메모리가 모자랍니다");
    return p;
}

static void *xcalloc(size_t count, size_t size) {
    void *p = calloc(count ? count : 1, size);
    if (p == NULL) die("메모리가 모자랍니다");
    return p;
}

static void read_file(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        exit(2);
    }
    long size = -1;
    if (fseek(fp, 0, SEEK_END) == 0) size = ftell(fp);
    if (size < 0 || fseek(fp, 0, SEEK_SET) != 0) die("파일 크기를 알 수 없습니다");
    f->buf = xmalloc((size_t)size);
    if (fread(f->buf, 1, (size_t)size, fp) != (size_t)size) die("파일을 읽지 못했습니다");
    fclose(fp);

    int n = 0;
    for (long i = 0; i < size; i++) n += f->buf[i] == '\n';
    if (size > 0 && f->buf[size - 1] != '\n') n++; /* 마지막 LF가 없어도 한 줄이다 */

    f->n = n;
    f->line = xmalloc((size_t)n * sizeof *f->line);
    f->len = xmalloc((size_t)n * sizeof *f->len);
    const char *p = f->buf, *end = f->buf + size;
    for (int i = 0; i < n; i++) {
        const char *q = memchr(p, '\n', (size_t)(end - p));
        if (q == NULL) q = end;
        f->line[i] = p;
        f->len[i] = (int)(q - p);
        p = q + 1;
    }
}

/* ---------- 같은 줄에 같은 번호 붙이기 ---------- */
static int *slot_id;
static size_t slot_mask;
static const char **id_line;
static int *id_len;
static uint64_t *id_hash;
static int id_count;

static void intern_init(int lines) {
    size_t cap = 16;
    while (cap < 2 * (size_t)lines) cap *= 2;
    slot_id = xmalloc(cap * sizeof *slot_id);
    for (size_t i = 0; i < cap; i++) slot_id[i] = -1;
    slot_mask = cap - 1;
    id_line = xmalloc((size_t)lines * sizeof *id_line);
    id_len = xmalloc((size_t)lines * sizeof *id_len);
    id_hash = xmalloc((size_t)lines * sizeof *id_hash);
}

static int intern(const char *s, int len) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (int i = 0; i < len; i++) h = (h ^ (unsigned char)s[i]) * UINT64_C(1099511628211);
    size_t k = (size_t)(h ^ (h >> 32)) & slot_mask;
    while (slot_id[k] >= 0) {
        int id = slot_id[k];
        if (id_hash[id] == h && id_len[id] == len && memcmp(id_line[id], s, (size_t)len) == 0)
            return id;
        k = (k + 1) & slot_mask;
    }
    slot_id[k] = id_count;
    id_line[id_count] = s;
    id_len[id_count] = len;
    id_hash[id_count] = h;
    return id_count++;
}

/* ---------- 최장 공통 부분 수열 ---------- */
static int *A, *B;                  /* 줄 번호로 바꾼 두 파일 */
static int NB;                      /* 새 파일의 줄 수 */
static unsigned char *keepA, *keepB; /* 1이면 그대로 남는 줄 */
static int *occ_start, *occ_pos;    /* 번호마다 새 파일에서 나오는 위치(오름차순) */
static int *freq_index;             /* 자주 나오는 번호의 차례, 아니면 -1 */
static uint64_t *freq_bits[2];      /* 자주 나오는 줄의 위치 비트: [0] 앞에서부터, [1] 뒤에서부터 */
static size_t freq_words;
static uint64_t *match_bits;        /* 계산이 끝날 때마다 모두 0으로 되돌린다 */
static uint64_t *row_fwd, *row_bwd;

static void set_bit(uint64_t *bits, int i) {
    bits[i >> 6] |= UINT64_C(1) << (i & 63);
}

static int is_zero(const uint64_t *bits, int i) {
    return (int)(~(bits[i >> 6] >> (i & 63)) & 1);
}

static void build_index(void) {
    occ_start = xcalloc((size_t)id_count + 1, sizeof *occ_start);
    occ_pos = xmalloc((size_t)NB * sizeof *occ_pos);
    freq_index = xmalloc((size_t)id_count * sizeof *freq_index);

    for (int j = 0; j < NB; j++) occ_start[B[j] + 1]++;
    int nfreq = 0;
    for (int s = 0; s < id_count; s++) {
        freq_index[s] = occ_start[s + 1] >= FREQUENT ? nfreq++ : -1;
    }
    for (int s = 0; s < id_count; s++) occ_start[s + 1] += occ_start[s];

    int *next = xmalloc((size_t)id_count * sizeof *next);
    for (int s = 0; s < id_count; s++) next[s] = occ_start[s];
    for (int j = 0; j < NB; j++) occ_pos[next[B[j]]++] = j;
    free(next);

    freq_words = ((size_t)NB + 63) / 64 + 1; /* 밀어 읽을 때 쓰는 빈 칸 하나 포함 */
    for (int d = 0; d < 2; d++)
        freq_bits[d] = xcalloc((size_t)nfreq * freq_words, sizeof(uint64_t));
    for (int j = 0; j < NB; j++) {
        int f = freq_index[B[j]];
        if (f < 0) continue;
        set_bit(freq_bits[0] + (size_t)f * freq_words, j);
        set_bit(freq_bits[1] + (size_t)f * freq_words, NB - 1 - j);
    }
    match_bits = xcalloc(freq_words, sizeof(uint64_t));
    row_fwd = xmalloc(freq_words * sizeof(uint64_t));
    row_bwd = xmalloc(freq_words * sizeof(uint64_t));
}

/* sym이 pos 이후에 처음 나오는 곳의 occ_pos 첨자 */
static int first_occurrence(int sym, int pos) {
    int lo = occ_start[sym], hi = occ_start[sym + 1];
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (occ_pos[mid] < pos) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

/* B[b0..b1)에서 sym과 같은 자리를 match_bits에 표시한다. 하나도 없으면 0을 돌려준다. */
static int load_match(int sym, int b0, int b1, int backward, int words) {
    int f = freq_index[sym];
    if (f >= 0) {
        const uint64_t *src = freq_bits[backward] + (size_t)f * freq_words;
        int from = backward ? NB - b1 : b0;
        int shift = from & 63;
        src += from >> 6;
        if (shift == 0) {
            for (int w = 0; w < words; w++) match_bits[w] = src[w];
        } else {
            for (int w = 0; w < words; w++)
                match_bits[w] = (src[w] >> shift) | (src[w + 1] << (64 - shift));
        }
        return 1;
    }
    int found = 0, end = occ_start[sym + 1];
    for (int t = first_occurrence(sym, b0); t < end && occ_pos[t] < b1; t++) {
        set_bit(match_bits, backward ? b1 - 1 - occ_pos[t] : occ_pos[t] - b0);
        found = 1;
    }
    return found;
}

/* A[a0..a1)과 B[b0..b1)의 표에서 마지막 줄을 비트로 구한다. backward면 둘 다 뒤에서부터 본다. */
static void last_row(int a0, int a1, int b0, int b1, int backward, uint64_t *row) {
    int words = (b1 - b0 + 63) / 64;
    for (int w = 0; w < words; w++) row[w] = ~UINT64_C(0);
    for (int i = 0; i < a1 - a0; i++) {
        int sym = backward ? A[a1 - 1 - i] : A[a0 + i];
        if (!load_match(sym, b0, b1, backward, words)) continue;
        uint64_t carry = 0;
        for (int w = 0; w < words; w++) {
            uint64_t v = row[w], u = v & match_bits[w];
            uint64_t s = v + u;
            uint64_t c = s < v;
            uint64_t s2 = s + carry;
            c |= s2 < s;
            row[w] = s2 | (v ^ u);
            carry = c;
            match_bits[w] = 0;
        }
    }
}

static void solve(int a0, int a1, int b0, int b1) {
    while (a0 < a1 && b0 < b1 && A[a0] == B[b0]) {
        keepA[a0++] = 1;
        keepB[b0++] = 1;
    }
    while (a0 < a1 && b0 < b1 && A[a1 - 1] == B[b1 - 1]) {
        keepA[--a1] = 1;
        keepB[--b1] = 1;
    }
    if (a0 == a1 || b0 == b1) return;
    if (a1 - a0 == 1) {
        int t = first_occurrence(A[a0], b0);
        if (t < occ_start[A[a0] + 1] && occ_pos[t] < b1) {
            keepA[a0] = 1;
            keepB[occ_pos[t]] = 1;
        }
        return;
    }

    int mid = a0 + (a1 - a0) / 2, m = b1 - b0;
    last_row(a0, mid, b0, b1, 0, row_fwd);
    last_row(mid, a1, b0, b1, 1, row_bwd);

    /* left  = LCS(A[a0..mid), B[b0..b0+j)), right = LCS(A[mid..a1), B[b0+j..b1)) */
    int left = 0, right = 0;
    for (int r = 0; r < m; r++) right += is_zero(row_bwd, r);
    int best = right, cut = 0;
    for (int j = 1; j <= m; j++) {
        left += is_zero(row_fwd, j - 1);
        right -= is_zero(row_bwd, m - j);
        if (left + right > best) {
            best = left + right;
            cut = j;
        }
    }
    if (best == 0) return;
    solve(a0, mid, b0, b0 + cut);
    solve(mid, a1, b0 + cut, b1);
}

static void put_line(char mark, const char *s, int len) {
    putchar(mark);
    fwrite(s, 1, (size_t)len, stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    File old, new;
    read_file(argv[1], &old);
    read_file(argv[2], &new);

    intern_init(old.n + new.n);
    NB = new.n;
    A = xmalloc((size_t)old.n * sizeof *A);
    B = xmalloc((size_t)new.n * sizeof *B);
    for (int i = 0; i < old.n; i++) A[i] = intern(old.line[i], old.len[i]);
    for (int j = 0; j < new.n; j++) B[j] = intern(new.line[j], new.len[j]);
    free(slot_id);
    free(id_line);
    free(id_len);
    free(id_hash);

    keepA = xcalloc((size_t)old.n, 1);
    keepB = xcalloc((size_t)new.n, 1);
    build_index();
    solve(0, old.n, 0, new.n);

    int i = 0, j = 0;
    while (i < old.n || j < new.n) {
        if (i < old.n && !keepA[i]) {
            put_line('-', old.line[i], old.len[i]);
            i++;
        } else if (j < new.n && !keepB[j]) {
            put_line('+', new.line[j], new.len[j]);
            j++;
        } else { /* 남은 줄의 수는 양쪽이 같고 차례대로 짝이 맞는다 */
            put_line(' ', old.line[i], old.len[i]);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력하지 못했습니다");
    return 0;
}
