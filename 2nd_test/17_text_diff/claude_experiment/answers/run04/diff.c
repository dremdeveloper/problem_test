/* 프로젝트 17 텍스트 비교기: ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 앞뒤의 같은 줄을 잘라 낸다.
 * 3. 남은 범위는 옛 파일을 반으로 나누고, 최장 공통 부분 수열이 지나가는
 *    새 파일의 지점을 찾아 두 문제로 나눈다(허시버그의 방법).
 *    표의 한 행은 이웃한 칸의 차이가 0 또는 1이므로 비트로 저장해 64칸씩 계산한다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    char *buf;
    size_t *start;  /* i번째 줄은 buf[start[i]]부터 start[i+1]-start[i]-1바이트 */
    int n;
    int *id;        /* 줄 번호표 */
    char *keep;     /* 그대로 남는 줄이면 1 */
} Text;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(EXIT_FAILURE);
}

static void *xmalloc(size_t size) {
    void *p = malloc(size ? size : 1);
    if (p == NULL) die("메모리 부족");
    return p;
}

static void readText(const char *path, Text *t) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) die("파일을 열 수 없습니다");
    if (fseek(fp, 0, SEEK_END) != 0) die("파일 크기를 알 수 없습니다");
    long len = ftell(fp);
    if (len < 0) die("파일 크기를 알 수 없습니다");
    rewind(fp);

    size_t size = (size_t)len;
    t->buf = xmalloc(size);
    if (size > 0 && fread(t->buf, 1, size, fp) != size) die("파일을 읽을 수 없습니다");
    fclose(fp);

    size_t lines = 0;
    for (size_t i = 0; i < size; i++)
        if (t->buf[i] == '\n') lines++;
    int noFinalLF = size > 0 && t->buf[size - 1] != '\n';
    if (noFinalLF) lines++;

    t->n = (int)lines;
    t->start = xmalloc((lines + 1) * sizeof(size_t));
    size_t k = 0;
    t->start[k++] = 0;
    for (size_t i = 0; i < size; i++)
        if (t->buf[i] == '\n') t->start[k++] = i + 1;
    if (noFinalLF) t->start[k++] = size + 1;    /* LF가 있는 셈 친다 */

    t->id = xmalloc(lines * sizeof(int));
    t->keep = xmalloc(lines);
    memset(t->keep, 0, lines);
}

static const char *lineAt(const Text *t, int i, size_t *len) {
    *len = t->start[i + 1] - t->start[i] - 1;
    return t->buf + t->start[i];
}

/* ---------- 줄에 번호 붙이기 ---------- */
static int assignIds(Text *a, Text *b) {
    size_t total = (size_t)a->n + (size_t)b->n;
    size_t cap = 16;
    while (cap < total * 2) cap *= 2;
    int *table = xmalloc(cap * sizeof(int));            /* 번호 + 1, 0은 빈칸 */
    memset(table, 0, cap * sizeof(int));
    const char **repr = xmalloc(total * sizeof(char *));  /* 번호별 대표 줄 */
    unsigned short *rlen = xmalloc(total * sizeof(unsigned short));
    uint32_t *rhash = xmalloc(total * sizeof(uint32_t));
    int count = 0;

    Text *files[2] = {a, b};
    for (int f = 0; f < 2; f++) {
        Text *t = files[f];
        for (int i = 0; i < t->n; i++) {
            size_t len;
            const char *s = lineAt(t, i, &len);
            if (len > 65535) die("줄이 너무 깁니다");
            uint32_t h = 2166136261u;                   /* FNV-1a */
            for (size_t k = 0; k < len; k++) h = (h ^ (unsigned char)s[k]) * 16777619u;

            size_t p = (h ^ (h >> 15)) & (cap - 1);
            for (;;) {
                int e = table[p];
                if (e == 0) {
                    repr[count] = s;
                    rlen[count] = (unsigned short)len;
                    rhash[count] = h;
                    t->id[i] = count++;
                    table[p] = count;
                    break;
                }
                e--;
                if (rhash[e] == h && rlen[e] == len && memcmp(repr[e], s, len) == 0) {
                    t->id[i] = e;
                    break;
                }
                p = (p + 1) & (cap - 1);
            }
        }
    }
    free(table);
    free(repr);
    free(rlen);
    free(rhash);
    return count;
}

/* ---------- 최장 공통 부분 수열 ---------- */
static Text oldT, newT;
static int *headOf, *cntOf, *slotOf;    /* 번호별: 첫 위치, 개수, dense의 칸 */
static int *nextPos;                    /* 같은 번호가 나오는 다음 위치 */
static uint64_t *rowF, *rowB, *sparse, *dense;

/* x[0..n)과 y[0..m)의 표에서 마지막 행을 V에 비트로 남긴다.
 * V의 아래 k비트에 있는 0의 개수 = LCS(x의 앞 k줄, y 전체)
 * rev가 1이면 x와 y를 모두 뒤집어 계산한다. */
static void lastRow(const int *x, int n, const int *y, int m, int rev, uint64_t *V) {
    int W = (n + 63) / 64, used = 0;
    for (int w = 0; w < W; w++) V[w] = ~(uint64_t)0;

    for (int i = 0; i < n; i++) {
        int c = rev ? x[n - 1 - i] : x[i];
        nextPos[i] = headOf[c];
        headOf[c] = i;
        cntOf[c]++;
    }
    /* W번보다 많이 나오는 번호는 64개가 안 되므로 비트 배열을 미리 만들어 둔다 */
    for (int i = 0; i < n; i++) {
        int c = x[i];
        if (cntOf[c] <= W || slotOf[c] >= 0) continue;
        uint64_t *M = dense + (size_t)used * (size_t)W;
        memset(M, 0, (size_t)W * sizeof(uint64_t));
        for (int p = headOf[c]; p >= 0; p = nextPos[p]) M[p / 64] |= (uint64_t)1 << (p % 64);
        slotOf[c] = used++;
    }

    for (int j = 0; j < m; j++) {
        int c = rev ? y[m - 1 - j] : y[j];
        if (headOf[c] < 0) continue;    /* x에 없는 줄이면 행이 그대로다 */
        uint64_t *M;
        if (slotOf[c] >= 0) {
            M = dense + (size_t)slotOf[c] * (size_t)W;
        } else {
            M = sparse;
            for (int p = headOf[c]; p >= 0; p = nextPos[p]) M[p / 64] |= (uint64_t)1 << (p % 64);
        }
        uint64_t carry = 0;
        for (int w = 0; w < W; w++) {   /* V = (V + (V & M)) | (V & ~M) */
            uint64_t v = V[w], u = v & M[w];
            uint64_t s1 = v + u;
            uint64_t s2 = s1 + carry;
            carry = (uint64_t)((s1 < v) | (s2 < s1));
            V[w] = s2 | (v & ~M[w]);
        }
        if (slotOf[c] < 0)
            for (int p = headOf[c]; p >= 0; p = nextPos[p]) sparse[p / 64] = 0;
    }

    for (int i = 0; i < n; i++) {
        headOf[x[i]] = -1;
        cntOf[x[i]] = 0;
        slotOf[x[i]] = -1;
    }
}

static int isStep(const uint64_t *V, int i) {
    return (int)((~V[i / 64] >> (i % 64)) & 1);
}

/* 옛 파일 [ol, oh)와 새 파일 [nl, nh)에서 남길 줄을 표시한다 */
static void solve(int ol, int oh, int nl, int nh) {
    const int *a = oldT.id, *b = newT.id;
    while (ol < oh && nl < nh && a[ol] == b[nl]) {
        oldT.keep[ol++] = 1;
        newT.keep[nl++] = 1;
    }
    while (ol < oh && nl < nh && a[oh - 1] == b[nh - 1]) {
        oldT.keep[--oh] = 1;
        newT.keep[--nh] = 1;
    }
    if (ol == oh || nl == nh) return;
    if (oh - ol == 1) {
        for (int j = nl; j < nh; j++) {
            if (a[ol] == b[j]) {
                oldT.keep[ol] = 1;
                newT.keep[j] = 1;
                return;
            }
        }
        return;
    }

    int mid = ol + (oh - ol) / 2, n = nh - nl;
    lastRow(b + nl, n, a + ol, mid - ol, 0, rowF);
    lastRow(b + nl, n, a + mid, oh - mid, 1, rowB);

    /* k: 새 파일에서 앞쪽 절반과 맞출 줄 수. 두 길이의 합이 가장 큰 곳을 고른다 */
    int front = 0, back = 0, bestK = 0;
    for (int i = 0; i < n; i++) back += isStep(rowB, i);
    int best = back;
    for (int k = 1; k <= n; k++) {
        front += isStep(rowF, k - 1);
        back -= isStep(rowB, n - k);
        if (front + back > best) {
            best = front + back;
            bestK = k;
        }
    }
    solve(ol, mid, nl, nl + bestK);
    solve(mid, oh, nl + bestK, nh);
}

static void putLine(char mark, const Text *t, int i) {
    size_t len;
    const char *s = lineAt(t, i, &len);
    putchar(mark);
    fwrite(s, 1, len, stdout);
    putchar('\n');
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return EXIT_FAILURE;
    }
    readText(argv[1], &oldT);
    readText(argv[2], &newT);
    int ids = assignIds(&oldT, &newT);

    size_t W = ((size_t)newT.n + 63) / 64;
    headOf = xmalloc((size_t)ids * sizeof(int));
    cntOf = xmalloc((size_t)ids * sizeof(int));
    slotOf = xmalloc((size_t)ids * sizeof(int));
    for (int i = 0; i < ids; i++) {
        headOf[i] = -1;
        cntOf[i] = 0;
        slotOf[i] = -1;
    }
    nextPos = xmalloc((size_t)newT.n * sizeof(int));
    rowF = xmalloc(W * sizeof(uint64_t));
    rowB = xmalloc(W * sizeof(uint64_t));
    sparse = xmalloc(W * sizeof(uint64_t));
    memset(sparse, 0, W * sizeof(uint64_t));
    dense = xmalloc(64 * W * sizeof(uint64_t));

    solve(0, oldT.n, 0, newT.n);

    int i = 0, j = 0;
    while (i < oldT.n || j < newT.n) {
        if (i < oldT.n && !oldT.keep[i]) putLine('-', &oldT, i++);
        else if (j < newT.n && !newT.keep[j]) putLine('+', &newT, j++);
        else {
            putLine(' ', &oldT, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력할 수 없습니다");
    return 0;
}
