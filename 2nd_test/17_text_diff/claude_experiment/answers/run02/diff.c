/* 프로젝트 17 줄 단위 텍스트 비교기
 *   ./diff 옛파일 새파일 > 변경내역
 * 1. 해시 테이블로 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 앞뒤의 같은 줄을 잘라 낸다.
 * 3. 옛 파일을 반으로 나누고, 최장 공통 부분 수열이 지나는 새 파일의 지점을 찾아
 *    두 문제로 나눈다(허시버그). 표의 한 줄은 비트 벡터로 64칸씩 계산한다.
 *    비트 벡터의 0인 비트 수가 그 앞까지의 공통 부분 수열 길이다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALL_ONES (~(uint64_t)0)

typedef struct {
    char *buf;
    size_t *start; /* 줄의 시작 위치 */
    int *len;
    int *id;
    int n;
} File;

static File A, B;
static unsigned char *keepA, *keepB;

static int *occStart, *occ; /* 번호마다 B에 나오는 위치(오름차순) */
static int *heavy;          /* 자주 나오는 번호의 비트맵 순번, 아니면 -1 */
static uint64_t *dense, *denseRev;
static size_t words;
static uint64_t *fwd, *bwd, *tmp;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(1);
}

static void *alloc(size_t count, size_t size) {
    void *p = calloc(count ? count : 1, size);
    if (p == NULL) die("메모리가 모자랍니다");
    return p;
}

/* ---------- 파일 읽기 ---------- */
static void readFile(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) die("파일을 열 수 없습니다");
    if (fseek(fp, 0, SEEK_END) != 0) die("파일 크기를 알 수 없습니다");
    long size = ftell(fp);
    if (size < 0) die("파일 크기를 알 수 없습니다");
    rewind(fp);
    f->buf = alloc((size_t)size + 1, 1);
    if (fread(f->buf, 1, (size_t)size, fp) != (size_t)size) die("파일을 읽지 못했습니다");
    fclose(fp);

    size_t end = (size_t)size;
    int n = 0;
    for (size_t pos = 0; pos < end; n++) {
        char *lf = memchr(f->buf + pos, '\n', end - pos);
        pos = lf ? (size_t)(lf - f->buf) + 1 : end;
    }
    f->n = n;
    f->start = alloc((size_t)n, sizeof *f->start);
    f->len = alloc((size_t)n, sizeof *f->len);
    f->id = alloc((size_t)n, sizeof *f->id);
    size_t pos = 0;
    for (int i = 0; i < n; i++) {
        char *lf = memchr(f->buf + pos, '\n', end - pos);
        size_t stop = lf ? (size_t)(lf - f->buf) : end;
        f->start[i] = pos;
        f->len[i] = (int)(stop - pos);
        pos = stop + 1;
    }
}

/* ---------- 줄에 번호 붙이기 ---------- */
typedef struct {
    uint64_t hash;
    const char *text;
    int len;
    int id; /* -1이면 빈칸 */
} Slot;

static Slot *table;
static size_t tableMask;
static int idCount;

static void numberLines(File *f) {
    for (int i = 0; i < f->n; i++) {
        const char *s = f->buf + f->start[i];
        int len = f->len[i];
        uint64_t h = 14695981039346656037ULL;
        for (int k = 0; k < len; k++) {
            h ^= (unsigned char)s[k];
            h *= 1099511628211ULL;
        }
        size_t p = (size_t)(h ^ (h >> 32)) & tableMask;
        while (table[p].id >= 0) {
            if (table[p].hash == h && table[p].len == len &&
                memcmp(table[p].text, s, (size_t)len) == 0)
                break;
            p = (p + 1) & tableMask;
        }
        if (table[p].id < 0) {
            table[p].hash = h;
            table[p].text = s;
            table[p].len = len;
            table[p].id = idCount++;
        }
        f->id[i] = table[p].id;
    }
}

static void assignIds(void) {
    size_t cap = 16;
    while (cap < 2 * ((size_t)A.n + (size_t)B.n)) cap *= 2;
    table = alloc(cap, sizeof *table);
    for (size_t i = 0; i < cap; i++) table[i].id = -1;
    tableMask = cap - 1;
    numberLines(&A);
    numberLines(&B);
    free(table);
}

/* B에서 번호마다 나오는 위치를 모은다. 자주 나오는 번호(64개 이하)는 비트맵으로 둔다. */
static void buildIndex(void) {
    occStart = alloc((size_t)idCount + 1, sizeof *occStart);
    occ = alloc((size_t)B.n, sizeof *occ);
    heavy = alloc((size_t)idCount, sizeof *heavy);
    for (int j = 0; j < B.n; j++) occStart[B.id[j] + 1]++;
    for (int k = 0; k < idCount; k++) occStart[k + 1] += occStart[k];
    int *next = alloc((size_t)idCount, sizeof *next);
    for (int k = 0; k < idCount; k++) next[k] = occStart[k];
    for (int j = 0; j < B.n; j++) occ[next[B.id[j]]++] = j;
    free(next);

    words = ((size_t)B.n + 63) / 64;
    fwd = alloc(words, sizeof *fwd);
    bwd = alloc(words, sizeof *bwd);
    tmp = alloc(words, sizeof *tmp);

    int h = 0;
    for (int k = 0; k < idCount; k++)
        heavy[k] = (size_t)(occStart[k + 1] - occStart[k]) > words ? h++ : -1;
    dense = alloc((size_t)h * words, sizeof *dense);
    denseRev = alloc((size_t)h * words, sizeof *denseRev);
    for (int j = 0; j < B.n; j++) {
        int k = heavy[B.id[j]];
        if (k < 0) continue;
        int r = B.n - 1 - j;
        dense[(size_t)k * words + (size_t)(j >> 6)] |= (uint64_t)1 << (j & 63);
        denseRev[(size_t)k * words + (size_t)(r >> 6)] |= (uint64_t)1 << (r & 63);
    }
}

/* ---------- 표의 한 줄 계산 ---------- */
/* mask는 first~last 워드에서만 유효하다. vec = (vec + (vec & mask)) | (vec & ~mask) */
static void advance(uint64_t *vec, const uint64_t *mask, int first, int last, int hi,
                    uint64_t firstMask, uint64_t lastMask) {
    uint64_t carry = 0;
    for (int w = first; w <= hi; w++) {
        uint64_t m = 0;
        if (w <= last) {
            m = mask[w];
            if (w == first) m &= firstMask;
            if (w == last) m &= lastMask;
        } else if (carry == 0) {
            break;
        }
        uint64_t v = vec[w];
        uint64_t s = v + (v & m);
        uint64_t c = s < v;
        s += carry;
        c |= s < carry;
        vec[w] = s | (v & ~m);
        carry = c;
    }
}

/* 번호 id가 B에서 b0 이상의 위치에 처음 나오는 occ의 첨자 */
static int firstOcc(int id, int b0) {
    int lo = occStart[id], hi = occStart[id + 1];
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (occ[mid] < b0) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

/* rev가 1이면 B를 뒤집은 위치(B.n - 1 - j)를 비트 번호로 쓴다 */
static void addLine(int id, int b0, int b1, int rev) {
    int lo = rev ? B.n - b1 : b0;
    int hi = rev ? B.n - 1 - b0 : b1 - 1;
    uint64_t *vec = rev ? bwd : fwd;

    if (heavy[id] >= 0) {
        const uint64_t *mask = (rev ? denseRev : dense) + (size_t)heavy[id] * words;
        advance(vec, mask, lo >> 6, hi >> 6, hi >> 6,
                ALL_ONES << (lo & 63), ALL_ONES >> (63 - (hi & 63)));
        return;
    }
    int s = firstOcc(id, b0), e = s;
    int minBit = B.n, maxBit = -1;
    for (; e < occStart[id + 1] && occ[e] < b1; e++) {
        int bit = rev ? B.n - 1 - occ[e] : occ[e];
        tmp[bit >> 6] |= (uint64_t)1 << (bit & 63);
        if (bit < minBit) minBit = bit;
        if (bit > maxBit) maxBit = bit;
    }
    if (e == s) return;
    advance(vec, tmp, minBit >> 6, maxBit >> 6, hi >> 6, ALL_ONES, ALL_ONES);
    for (int k = s; k < e; k++) {
        int bit = rev ? B.n - 1 - occ[k] : occ[k];
        tmp[bit >> 6] = 0;
    }
}

static int isZero(const uint64_t *vec, int bit) {
    return (int)(~vec[bit >> 6] >> (bit & 63) & 1);
}

/* A[a0, a1)과 B[b0, b1)의 공통 줄에 표시한다 */
static void solve(int a0, int a1, int b0, int b1) {
    while (a0 < a1 && b0 < b1 && A.id[a0] == B.id[b0]) {
        keepA[a0++] = 1;
        keepB[b0++] = 1;
    }
    while (a0 < a1 && b0 < b1 && A.id[a1 - 1] == B.id[b1 - 1]) {
        keepA[--a1] = 1;
        keepB[--b1] = 1;
    }
    if (a0 == a1 || b0 == b1) return;
    if (a1 - a0 == 1) {
        int id = A.id[a0], k = firstOcc(id, b0);
        if (k < occStart[id + 1] && occ[k] < b1) {
            keepA[a0] = 1;
            keepB[occ[k]] = 1;
        }
        return;
    }

    int mid = a0 + (a1 - a0) / 2;
    for (int w = b0 >> 6; w <= (b1 - 1) >> 6; w++) fwd[w] = ALL_ONES;
    for (int w = (B.n - b1) >> 6; w <= (B.n - 1 - b0) >> 6; w++) bwd[w] = ALL_ONES;
    for (int i = a0; i < mid; i++) addLine(A.id[i], b0, b1, 0);
    for (int i = a1 - 1; i >= mid; i--) addLine(A.id[i], b0, b1, 1);

    /* 앞쪽 길이 + 뒤쪽 길이가 가장 큰 지점 cut을 찾는다 */
    int front = 0, back = 0;
    for (int j = b0; j < b1; j++) back += isZero(bwd, B.n - 1 - j);
    int best = back, cut = b0;
    for (int j = b0; j < b1; j++) {
        front += isZero(fwd, j);
        back -= isZero(bwd, B.n - 1 - j);
        if (front + back > best) {
            best = front + back;
            cut = j + 1;
        }
    }
    solve(a0, mid, b0, cut);
    solve(mid, a1, cut, b1);
}

/* ---------- 출력 ---------- */
static void printLine(char mark, const File *f, int i) {
    putchar(mark);
    fwrite(f->buf + f->start[i], 1, (size_t)f->len[i], stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 1;
    }
    readFile(argv[1], &A);
    readFile(argv[2], &B);
    assignIds();
    buildIndex();
    keepA = alloc((size_t)A.n, 1);
    keepB = alloc((size_t)B.n, 1);
    solve(0, A.n, 0, B.n);

    int i = 0, j = 0;
    while (i < A.n || j < B.n) {
        if (i < A.n && !keepA[i]) {
            printLine('-', &A, i++);
        } else if (j < B.n && !keepB[j]) {
            printLine('+', &B, j++);
        } else { /* 둘 다 유지한 줄이고 내용이 같다 */
            printLine(' ', &A, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력하지 못했습니다");
    return 0;
}
