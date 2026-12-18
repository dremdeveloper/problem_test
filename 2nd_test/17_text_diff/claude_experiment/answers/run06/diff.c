/* 줄 단위 텍스트 비교기:  ./diff 옛파일 새파일
 *
 * 1. 내용이 같은 줄에 같은 번호를 붙인다(해시값이 같으면 문자열도 비교).
 * 2. 상대 파일에 아예 없는 줄은 공통 줄이 될 수 없으므로 미리 뺀다.
 * 3. 앞뒤의 같은 줄을 잘라 낸 뒤, 양 끝에서 동시에 편집 경로를 늘려
 *    가장 짧은 경로가 지나는 가운데 지점을 찾고 반으로 나눈다
 *    (마이어스의 선형 공간 알고리즘). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    char *data;
    size_t size;
    int n;         /* 줄 수 */
    size_t *start; /* 각 줄의 시작 */
    int *len;      /* LF를 뺀 길이 */
    int *id;       /* 줄 번호(내용이 같으면 같다) */
} File;

static void die(const char *msg) {
    fprintf(stderr, "diff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) die("메모리 부족");
    return p;
}

static void load(File *f, const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) die("파일을 열 수 없습니다");
    size_t cap = 1 << 16, got;
    f->data = xmalloc(cap);
    f->size = 0;
    while ((got = fread(f->data + f->size, 1, cap - f->size, fp)) > 0) {
        f->size += got;
        if (f->size == cap) {
            cap *= 2;
            char *p = realloc(f->data, cap);
            if (!p) die("메모리 부족");
            f->data = p;
        }
    }
    if (ferror(fp)) die("파일을 읽을 수 없습니다");
    fclose(fp);

    int n = 0;
    for (size_t i = 0; i < f->size; i++) n += f->data[i] == '\n';
    if (f->size > 0 && f->data[f->size - 1] != '\n') n++; /* 마지막 LF가 없는 줄 */
    f->n = n;
    f->start = xmalloc((size_t)n * sizeof *f->start);
    f->len = xmalloc((size_t)n * sizeof *f->len);
    f->id = xmalloc((size_t)n * sizeof *f->id);
    size_t pos = 0;
    for (int i = 0; i < n; i++) {
        const char *s = f->data + pos;
        const char *e = memchr(s, '\n', f->size - pos);
        size_t len = e ? (size_t)(e - s) : f->size - pos;
        f->start[i] = pos;
        f->len[i] = (int)len;
        pos += len + 1;
    }
}

/* ---- 줄 번호 붙이기 ---- */
typedef struct {
    uint64_t hash;
    const char *text;
    int len;
} Line;

static Line *lines; /* 서로 다른 줄 */
static int lineCount;
static int *table;  /* 번호 + 1, 비었으면 0 */
static size_t tableMask;

static int intern(const char *s, int len) {
    uint64_t h = 14695981039346656037ULL; /* FNV-1a */
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    size_t p = (size_t)(h ^ (h >> 32)) & tableMask;
    while (table[p]) {
        const Line *q = &lines[table[p] - 1];
        if (q->hash == h && q->len == len && memcmp(q->text, s, (size_t)len) == 0)
            return table[p] - 1;
        p = (p + 1) & tableMask;
    }
    lines[lineCount].hash = h;
    lines[lineCount].text = s;
    lines[lineCount].len = len;
    table[p] = ++lineCount;
    return lineCount - 1;
}

/* ---- 최장 공통 부분 수열 ---- */
static int *X, *Y;                 /* 걸러 낸 줄 번호 열 */
static int *Xi, *Yi;               /* 원래 줄 위치 */
static unsigned char *keepA, *keepB; /* 유지할 줄이면 1 */
static int *fd, *bd;               /* 대각선 x - y마다 가장 멀리 간 x */

#define FAR 0x3fffffff

/* X[x0..x1), Y[y0..y1)의 최소 편집 경로 위 가운데 지점을 찾는다 */
static void findMiddle(int x0, int x1, int y0, int y1, int *mx, int *my) {
    const int dmin = x0 - y1, dmax = x1 - y0;
    const int fmid = x0 - y0, bmid = x1 - y1;
    const int odd = (fmid - bmid) & 1;
    int fmin = fmid, fmax = fmid, bmin = bmid, bmax = bmid;
    fd[fmid] = x0;
    bd[bmid] = x1;
    for (;;) {
        /* 앞에서 한 걸음 */
        if (fmin > dmin) { fmin--; fd[fmin - 1] = -1; } else fmin++;
        if (fmax < dmax) { fmax++; fd[fmax + 1] = -1; } else fmax--;
        for (int d = fmax; d >= fmin; d -= 2) {
            int lo = fd[d - 1], hi = fd[d + 1];
            int x = lo < hi ? hi : lo + 1;
            int y = x - d;
            while (x < x1 && y < y1 && X[x] == Y[y]) { x++; y++; }
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= x) {
                *mx = x;
                *my = y;
                return;
            }
        }
        /* 뒤에서 한 걸음 */
        if (bmin > dmin) { bmin--; bd[bmin - 1] = FAR; } else bmin++;
        if (bmax < dmax) { bmax++; bd[bmax + 1] = FAR; } else bmax--;
        for (int d = bmax; d >= bmin; d -= 2) {
            int lo = bd[d - 1], hi = bd[d + 1];
            int x = lo < hi ? lo : hi - 1;
            int y = x - d;
            while (x > x0 && y > y0 && X[x - 1] == Y[y - 1]) { x--; y--; }
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && x <= fd[d]) {
                *mx = x;
                *my = y;
                return;
            }
        }
    }
}

static void solve(int x0, int x1, int y0, int y1) {
    while (x0 < x1 && y0 < y1 && X[x0] == Y[y0]) {
        keepA[Xi[x0++]] = 1;
        keepB[Yi[y0++]] = 1;
    }
    while (x0 < x1 && y0 < y1 && X[x1 - 1] == Y[y1 - 1]) {
        keepA[Xi[--x1]] = 1;
        keepB[Yi[--y1]] = 1;
    }
    if (x0 == x1 || y0 == y1) return;
    /* 여기서는 편집 횟수가 2 이상이라 양쪽 모두 반드시 작아진다 */
    int mx, my;
    findMiddle(x0, x1, y0, y1, &mx, &my);
    solve(x0, mx, y0, my);
    solve(mx, x1, my, y1);
}

static void put(char mark, const File *f, int i) {
    putchar(mark);
    fwrite(f->data + f->start[i], 1, (size_t)f->len[i], stdout);
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s 옛파일 새파일\n", argv[0]);
        return 2;
    }
    File a, b;
    load(&a, argv[1]);
    load(&b, argv[2]);

    size_t total = (size_t)a.n + (size_t)b.n, cap = 16;
    while (cap < total * 2) cap *= 2;
    tableMask = cap - 1;
    table = calloc(cap, sizeof *table);
    if (!table) die("메모리 부족");
    lines = xmalloc(total * sizeof *lines);
    for (int i = 0; i < a.n; i++) a.id[i] = intern(a.data + a.start[i], a.len[i]);
    for (int i = 0; i < b.n; i++) b.id[i] = intern(b.data + b.start[i], b.len[i]);
    free(table);
    free(lines);

    /* 상대 파일에도 있는 줄만 남긴다 */
    unsigned char *seen = calloc((size_t)lineCount + 1, 1);
    keepA = calloc((size_t)a.n + 1, 1);
    keepB = calloc((size_t)b.n + 1, 1);
    if (!seen || !keepA || !keepB) die("메모리 부족");
    for (int i = 0; i < a.n; i++) seen[a.id[i]] |= 1;
    for (int i = 0; i < b.n; i++) seen[b.id[i]] |= 2;
    X = xmalloc((size_t)a.n * sizeof *X);
    Xi = xmalloc((size_t)a.n * sizeof *Xi);
    Y = xmalloc((size_t)b.n * sizeof *Y);
    Yi = xmalloc((size_t)b.n * sizeof *Yi);
    int nx = 0, ny = 0;
    for (int i = 0; i < a.n; i++)
        if (seen[a.id[i]] == 3) { X[nx] = a.id[i]; Xi[nx++] = i; }
    for (int i = 0; i < b.n; i++)
        if (seen[b.id[i]] == 3) { Y[ny] = b.id[i]; Yi[ny++] = i; }
    free(seen);

    /* 대각선 번호는 -(ny + 1)부터 nx + 1까지 */
    size_t width = (size_t)nx + (size_t)ny + 3;
    int *fbuf = xmalloc(width * sizeof *fbuf);
    int *bbuf = xmalloc(width * sizeof *bbuf);
    fd = fbuf + ny + 1;
    bd = bbuf + ny + 1;
    solve(0, nx, 0, ny);

    int i = 0, j = 0;
    while (i < a.n || j < b.n) {
        if (i < a.n && !keepA[i]) {
            put('-', &a, i++);
        } else if (j < b.n && !keepB[j]) {
            put('+', &b, j++);
        } else {
            if (i >= a.n || j >= b.n || a.id[i] != b.id[j]) die("내부 오류: 공통 줄이 어긋났습니다");
            put(' ', &a, i);
            i++;
            j++;
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout)) die("출력 오류");
    return 0;
}
