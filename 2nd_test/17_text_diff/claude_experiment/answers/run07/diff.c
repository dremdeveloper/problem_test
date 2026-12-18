/* 프로젝트 17: 줄 단위 텍스트 비교기
 *   ./diff 옛파일 새파일
 *
 * 1. 해시 테이블로 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 내용도 비교).
 * 2. 상대 파일에 아예 없는 줄은 공통 줄이 될 수 없으므로 먼저 삭제/추가로 정한다.
 * 3. 앞뒤의 같은 줄을 잘라 내고, 가장 적은 편집 경로의 가운데 지점을 양쪽에서
 *    찾아 문제를 둘로 나눈다(마이어스의 선형 메모리 알고리즘).
 * 2차원 표를 만들지 않으므로 추가 메모리는 줄 수에 비례한다. */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t size;
    int count;          /* 줄 수 */
    size_t *start;      /* 줄의 시작 위치 */
    int *len;           /* LF를 뺀 길이 */
    int *id;            /* 내용이 같으면 같은 번호 */
    char *changed;      /* 삭제 또는 추가된 줄이면 1 */
} File;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t size) {
    void *p = malloc(size ? size : 1);
    if (p == NULL) die("out of memory");
    return p;
}

/* ---- 파일 읽기 ---- */
static void readFile(const char *path, File *f) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        exit(2);
    }
    size_t cap = (size_t)1 << 20, got;
    f->data = xmalloc(cap);
    f->size = 0;
    while ((got = fread(f->data + f->size, 1, cap - f->size, fp)) > 0) {
        f->size += got;
        if (f->size == cap) {
            cap *= 2;
            char *p = realloc(f->data, cap);
            if (p == NULL) die("out of memory");
            f->data = p;
        }
    }
    if (ferror(fp)) die("read error");
    fclose(fp);

    int lines = 0;
    for (size_t i = 0; i < f->size; i++)
        if (f->data[i] == '\n') lines++;
    if (f->size > 0 && f->data[f->size - 1] != '\n') lines++;   /* LF 없는 마지막 줄 */

    f->count = lines;
    f->start = xmalloc((size_t)lines * sizeof *f->start);
    f->len = xmalloc((size_t)lines * sizeof *f->len);
    f->id = xmalloc((size_t)lines * sizeof *f->id);
    f->changed = xmalloc((size_t)lines);
    memset(f->changed, 0, (size_t)lines);

    size_t pos = 0;
    for (int i = 0; i < lines; i++) {
        size_t end = pos;
        while (end < f->size && f->data[end] != '\n') end++;
        f->start[i] = pos;
        f->len[i] = (int)(end - pos);
        pos = end + 1;
    }
}

/* ---- 줄에 번호 붙이기 ---- */
typedef struct {
    const char *text;
    uint64_t hash;
    int len;
} Entry;

static Entry *entries;
static int entryCount;
static int *slots;              /* 번호 + 1, 빈칸은 0 */
static size_t slotMask;

static int internLine(const char *text, int len) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)text[i];
        h *= UINT64_C(1099511628211);
    }
    size_t pos = (size_t)(h ^ (h >> 32)) & slotMask;
    while (slots[pos] != 0) {
        const Entry *e = &entries[slots[pos] - 1];
        if (e->hash == h && e->len == len && memcmp(e->text, text, (size_t)len) == 0)
            return slots[pos] - 1;
        pos = (pos + 1) & slotMask;
    }
    entries[entryCount].text = text;
    entries[entryCount].hash = h;
    entries[entryCount].len = len;
    slots[pos] = ++entryCount;
    return entryCount - 1;
}

static void assignIds(File *a, File *b) {
    size_t total = (size_t)a->count + (size_t)b->count;
    size_t cap = 16;
    while (cap < total * 2) cap *= 2;
    slotMask = cap - 1;
    slots = calloc(cap, sizeof *slots);
    if (slots == NULL) die("out of memory");
    entries = xmalloc(total * sizeof *entries);
    for (int i = 0; i < a->count; i++) a->id[i] = internLine(a->data + a->start[i], a->len[i]);
    for (int i = 0; i < b->count; i++) b->id[i] = internLine(b->data + b->start[i], b->len[i]);
    free(slots);
    free(entries);
}

/* ---- 가장 적은 편집 찾기 ---- */
static int *X, *Y;              /* 비교할 줄의 번호 */
static int *xLine, *yLine;      /* 원래 줄 위치 */
static char *xChanged, *yChanged;
static int *fd, *bd;            /* 대각선 x - y마다 앞/뒤에서 가장 멀리 간 x */

/* [xlo, xhi)와 [ylo, yhi)를 잇는 최소 편집 경로 위의 가운데 지점을 찾는다.
 * 두 구간 모두 비어 있지 않고, 첫 줄끼리와 마지막 줄끼리 서로 다를 때만 부른다. */
static void findMiddle(int xlo, int xhi, int ylo, int yhi, int *xmid, int *ymid) {
    const int dmin = xlo - yhi, dmax = xhi - ylo;
    const int fmid = xlo - ylo, bmid = xhi - yhi;
    const int odd = (fmid - bmid) & 1;
    int fmin = fmid, fmax = fmid, bmin = bmid, bmax = bmid;

    fd[fmid] = xlo;
    bd[bmid] = xhi;
    for (;;) {
        /* 앞에서 한 번 더 편집한다 */
        if (fmin > dmin) fd[--fmin - 1] = -1; else ++fmin;
        if (fmax < dmax) fd[++fmax + 1] = -1; else --fmax;
        for (int d = fmax; d >= fmin; d -= 2) {
            int lo = fd[d - 1], hi = fd[d + 1];
            int x = lo < hi ? hi : lo + 1;
            int y = x - d;
            while (x < xhi && y < yhi && X[x] == Y[y]) { x++; y++; }
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= x) {
                *xmid = x;
                *ymid = y;
                return;
            }
        }
        /* 뒤에서 한 번 더 편집한다 */
        if (bmin > dmin) bd[--bmin - 1] = INT_MAX; else ++bmin;
        if (bmax < dmax) bd[++bmax + 1] = INT_MAX; else --bmax;
        for (int d = bmax; d >= bmin; d -= 2) {
            int lo = bd[d - 1], hi = bd[d + 1];
            int x = lo < hi ? lo : hi - 1;
            int y = x - d;
            while (xlo < x && ylo < y && X[x - 1] == Y[y - 1]) { x--; y--; }
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && x <= fd[d]) {
                *xmid = x;
                *ymid = y;
                return;
            }
        }
    }
}

static void compare(int xlo, int xhi, int ylo, int yhi) {
    while (xlo < xhi && ylo < yhi && X[xlo] == Y[ylo]) { xlo++; ylo++; }
    while (xlo < xhi && ylo < yhi && X[xhi - 1] == Y[yhi - 1]) { xhi--; yhi--; }
    if (xlo == xhi) {
        for (int j = ylo; j < yhi; j++) yChanged[yLine[j]] = 1;
    } else if (ylo == yhi) {
        for (int i = xlo; i < xhi; i++) xChanged[xLine[i]] = 1;
    } else {
        int xmid = 0, ymid = 0;
        findMiddle(xlo, xhi, ylo, yhi, &xmid, &ymid);
        compare(xlo, xmid, ylo, ymid);
        compare(xmid, xhi, ymid, yhi);
    }
}

/* 상대 파일에도 있는 줄만 모은다. 없는 줄은 바로 바뀐 줄로 표시한다 */
static int collect(File *f, const char *inOther, int *ids, int *lines) {
    int n = 0;
    for (int i = 0; i < f->count; i++) {
        if (inOther[f->id[i]]) {
            ids[n] = f->id[i];
            lines[n] = i;
            n++;
        } else {
            f->changed[i] = 1;
        }
    }
    return n;
}

static void findChanges(File *a, File *b) {
    char *inA = calloc((size_t)entryCount + 1, 1);
    char *inB = calloc((size_t)entryCount + 1, 1);
    if (inA == NULL || inB == NULL) die("out of memory");
    for (int i = 0; i < a->count; i++) inA[a->id[i]] = 1;
    for (int i = 0; i < b->count; i++) inB[b->id[i]] = 1;

    X = xmalloc((size_t)a->count * sizeof *X);
    Y = xmalloc((size_t)b->count * sizeof *Y);
    xLine = xmalloc((size_t)a->count * sizeof *xLine);
    yLine = xmalloc((size_t)b->count * sizeof *yLine);
    int n = collect(a, inB, X, xLine);
    int m = collect(b, inA, Y, yLine);
    xChanged = a->changed;
    yChanged = b->changed;

    /* 대각선 번호는 -m - 1부터 n + 1까지 쓴다 */
    size_t diags = (size_t)n + (size_t)m + 3;
    int *fbuf = xmalloc(diags * sizeof *fbuf);
    int *bbuf = xmalloc(diags * sizeof *bbuf);
    fd = fbuf + m + 1;
    bd = bbuf + m + 1;
    compare(0, n, 0, m);

    free(fbuf);
    free(bbuf);
    free(X);
    free(Y);
    free(xLine);
    free(yLine);
    free(inA);
    free(inB);
}

/* ---- 출력 ---- */
static void printLine(char mark, const File *f, int i) {
    putchar(mark);
    fwrite(f->data + f->start[i], 1, (size_t)f->len[i], stdout);
    putchar('\n');
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s old new\n", argv[0]);
        return 2;
    }
    File a, b;
    readFile(argv[1], &a);
    readFile(argv[2], &b);
    assignIds(&a, &b);
    findChanges(&a, &b);

    int i = 0, j = 0;
    while (i < a.count || j < b.count) {
        if (i < a.count && a.changed[i]) {
            printLine('-', &a, i++);
        } else if (j < b.count && b.changed[j]) {
            printLine('+', &b, j++);
        } else {
            if (i >= a.count || j >= b.count) die("internal error");
            printLine(' ', &a, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("write error");
    return 0;
}
