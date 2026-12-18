/* 프로젝트 17: 줄 단위 텍스트 비교기 (C99)
 *   ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 앞뒤의 같은 줄을 잘라 내고, 옛 파일을 반으로 나눠 최장 공통 부분 수열이
 *    지나는 가운데 지점을 찾은 뒤 양쪽을 재귀로 푼다(허시버그의 방법).
 * 3. 표의 한 행은 이웃한 칸의 차이가 0 아니면 1이므로 한 칸을 1비트로 저장하고
 *    64칸씩 한꺼번에 계산한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *buf;
    size_t size;
    size_t *off; /* 각 줄의 시작 위치 */
    size_t *len; /* LF를 뺀 길이 */
    int n;
} File;

static File fa, fb;
static int *a, *b;             /* 줄 번호(내용이 같으면 같은 번호) */
static int *start, *pos;       /* b에서 번호 c가 나오는 위치: pos[start[c]..start[c+1]-1] */
static char *keepA, *keepB;    /* 공통 줄이면 1 */
static int *fwd, *bwd;         /* 가운데 지점을 찾을 때 쓰는 두 행 */
static uint64_t *V, *tmpMask, *cache;
static int *slot;              /* 자주 나오는 번호의 비트 마스크가 cache의 몇째 칸에 있는지 */

static void *xmalloc(size_t size) {
    void *p = malloc(size ? size : 1);
    if (p == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(2);
    }
    return p;
}

static void readFile(const char *name, File *f) {
    FILE *fp = fopen(name, "rb");
    if (fp == NULL) {
        perror(name);
        exit(2);
    }
    size_t cap = 1 << 16, got;
    f->buf = xmalloc(cap);
    f->size = 0;
    while ((got = fread(f->buf + f->size, 1, cap - f->size, fp)) > 0) {
        f->size += got;
        if (f->size == cap) {
            char *p = realloc(f->buf, cap * 2);
            if (p == NULL) {
                fprintf(stderr, "메모리 부족\n");
                exit(2);
            }
            f->buf = p;
            cap *= 2;
        }
    }
    if (ferror(fp)) {
        perror(name);
        exit(2);
    }
    fclose(fp);

    size_t lines = 0;
    for (size_t i = 0; i < f->size; i++)
        if (f->buf[i] == '\n') lines++;
    if (f->size > 0 && f->buf[f->size - 1] != '\n') lines++;
    f->n = (int)lines;
    f->off = xmalloc(lines * sizeof *f->off);
    f->len = xmalloc(lines * sizeof *f->len);

    size_t p = 0;
    for (size_t k = 0; k < lines; k++) {
        size_t q = p;
        while (q < f->size && f->buf[q] != '\n') q++;
        f->off[k] = p;
        f->len[k] = q - p;
        p = q + 1;
    }
}

/* ---- 줄에 번호 붙이기 ---- */
typedef struct {
    uint32_t hash;
    int id; /* -1이면 빈 칸 */
    const char *s;
    size_t len;
} Entry;

static Entry *table;
static size_t tableMask;
static int idCount = 0;

static int lineId(const char *s, size_t len) {
    uint32_t h = 2166136261u; /* FNV-1a */
    for (size_t i = 0; i < len; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
    size_t i = h & tableMask;
    while (table[i].id >= 0) {
        if (table[i].hash == h && table[i].len == len && memcmp(table[i].s, s, len) == 0)
            return table[i].id;
        i = (i + 1) & tableMask;
    }
    table[i].hash = h;
    table[i].id = idCount;
    table[i].s = s;
    table[i].len = len;
    return idCount++;
}

static void numberLines(void) {
    size_t cap = 1024, total = (size_t)fa.n + (size_t)fb.n;
    while (cap < total * 2) cap *= 2;
    table = xmalloc(cap * sizeof *table);
    tableMask = cap - 1;
    for (size_t i = 0; i < cap; i++) table[i].id = -1;
    a = xmalloc((size_t)fa.n * sizeof *a);
    b = xmalloc((size_t)fb.n * sizeof *b);
    for (int i = 0; i < fa.n; i++) a[i] = lineId(fa.buf + fa.off[i], fa.len[i]);
    for (int j = 0; j < fb.n; j++) b[j] = lineId(fb.buf + fb.off[j], fb.len[j]);
    free(table);

    start = xmalloc(((size_t)idCount + 1) * sizeof *start);
    pos = xmalloc((size_t)fb.n * sizeof *pos);
    int *fill = xmalloc((size_t)idCount * sizeof *fill);
    for (int c = 0; c <= idCount; c++) start[c] = 0;
    for (int j = 0; j < fb.n; j++) start[b[j] + 1]++;
    for (int c = 0; c < idCount; c++) start[c + 1] += start[c];
    for (int c = 0; c < idCount; c++) fill[c] = start[c];
    for (int j = 0; j < fb.n; j++) pos[fill[b[j]]++] = j;
    free(fill);
}

/* pos[lo..hi-1]에서 value 이상인 첫 자리 */
static int lowerBound(int lo, int hi, int value) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (pos[mid] < value) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

/* rev = 0: out[j] = LCS(a[alo..ahi), b[blo..blo+j))
 * rev = 1: out[j] = LCS(a[alo..ahi), b[bhi-j..bhi)), 둘 다 뒤에서부터 읽는다.
 * V의 j번 비트가 0이면 out[j+1] = out[j] + 1이라는 뜻이다. */
static void lcsRow(int alo, int ahi, int blo, int bhi, int rev, int *out) {
    int m = bhi - blo, rows = ahi - alo;
    int words = (m + 63) / 64;
    int slots = 0, usedId[64];
    for (int w = 0; w < words; w++) {
        V[w] = ~(uint64_t)0;
        tmpMask[w] = 0;
    }
    for (int r = 0; r < rows; r++) {
        int c = rev ? a[ahi - 1 - r] : a[alo + r];
        int lo = lowerBound(start[c], start[c + 1], blo);
        int hi = lowerBound(lo, start[c + 1], bhi);
        if (lo == hi) continue;

        /* 많이 나오는 번호는 마스크를 한 번만 만든다. 합이 m 이하라 64개를 넘지 않는다. */
        int frequent = hi - lo > words;
        uint64_t *M = tmpMask;
        int build = 1;
        if (frequent) {
            if (slot[c] < 0) {
                usedId[slots] = c;
                slot[c] = slots++;
                M = cache + (size_t)slot[c] * (size_t)words;
                memset(M, 0, (size_t)words * sizeof *M);
            } else {
                M = cache + (size_t)slot[c] * (size_t)words;
                build = 0;
            }
        }
        if (build) {
            for (int k = lo; k < hi; k++) {
                int bit = rev ? bhi - 1 - pos[k] : pos[k] - blo;
                M[bit / 64] |= (uint64_t)1 << (bit % 64);
            }
        }
        int first = (rev ? bhi - 1 - pos[hi - 1] : pos[lo] - blo) / 64;
        int last = (rev ? bhi - 1 - pos[lo] : pos[hi - 1] - blo) / 64;

        /* V = (V + (V & M)) | (V & ~M) */
        uint64_t carry = 0;
        for (int w = first; w < words && (w <= last || carry); w++) {
            uint64_t v = V[w], u = v & M[w];
            uint64_t s = v + u;
            uint64_t c1 = s < u;
            s += carry;
            c1 |= s < carry;
            V[w] = s | (v & ~M[w]);
            carry = c1;
        }
        if (!frequent) {
            for (int k = lo; k < hi; k++) {
                int bit = rev ? bhi - 1 - pos[k] : pos[k] - blo;
                M[bit / 64] = 0;
            }
        }
    }
    for (int k = 0; k < slots; k++) slot[usedId[k]] = -1;

    out[0] = 0;
    for (int j = 0; j < m; j++)
        out[j + 1] = out[j] + (int)(((V[j / 64] >> (j % 64)) & 1) ^ 1);
}

static void solve(int alo, int ahi, int blo, int bhi) {
    while (alo < ahi && blo < bhi && a[alo] == b[blo]) {
        keepA[alo++] = 1;
        keepB[blo++] = 1;
    }
    while (alo < ahi && blo < bhi && a[ahi - 1] == b[bhi - 1]) {
        keepA[--ahi] = 1;
        keepB[--bhi] = 1;
    }
    if (alo == ahi || blo == bhi) return;
    if (ahi - alo == 1) {
        for (int j = blo; j < bhi; j++) {
            if (b[j] == a[alo]) {
                keepA[alo] = keepB[j] = 1;
                return;
            }
        }
        return;
    }
    if (bhi - blo == 1) {
        for (int i = alo; i < ahi; i++) {
            if (a[i] == b[blo]) {
                keepA[i] = keepB[blo] = 1;
                return;
            }
        }
        return;
    }

    int mid = alo + (ahi - alo) / 2, m = bhi - blo;
    lcsRow(alo, mid, blo, bhi, 0, fwd);
    lcsRow(mid, ahi, blo, bhi, 1, bwd);
    int best = -1, cut = 0;
    for (int j = 0; j <= m; j++) {
        if (fwd[j] + bwd[m - j] > best) {
            best = fwd[j] + bwd[m - j];
            cut = j;
        }
    }
    if (best == 0) return; /* 공통 줄이 하나도 없다 */
    solve(alo, mid, blo, blo + cut);
    solve(mid, ahi, blo + cut, bhi);
}

static void printLine(char mark, const File *f, int k) {
    putchar(mark);
    fwrite(f->buf + f->off[k], 1, f->len[k], stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    readFile(argv[1], &fa);
    readFile(argv[2], &fb);
    numberLines();

    size_t words = ((size_t)fb.n + 63) / 64;
    keepA = xmalloc((size_t)fa.n);
    keepB = xmalloc((size_t)fb.n);
    memset(keepA, 0, (size_t)fa.n);
    memset(keepB, 0, (size_t)fb.n);
    fwd = xmalloc(((size_t)fb.n + 1) * sizeof *fwd);
    bwd = xmalloc(((size_t)fb.n + 1) * sizeof *bwd);
    V = xmalloc(words * sizeof *V);
    tmpMask = xmalloc(words * sizeof *tmpMask);
    cache = xmalloc(64 * words * sizeof *cache);
    slot = xmalloc((size_t)idCount * sizeof *slot);
    for (int c = 0; c < idCount; c++) slot[c] = -1;

    solve(0, fa.n, 0, fb.n);

    int i = 0, j = 0;
    while (i < fa.n || j < fb.n) {
        if (i < fa.n && !keepA[i]) printLine('-', &fa, i++);
        else if (j < fb.n && !keepB[j]) printLine('+', &fb, j++);
        else {
            printLine(' ', &fa, i++);
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) {
        fprintf(stderr, "출력 오류\n");
        return 2;
    }
    return 0;
}
