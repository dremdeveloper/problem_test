## 먼저 짚고 갈 점: 교과서식 LCS 표는 이 조건에서 쓸 수 없습니다

교과서에 나오는 LCS는 `dp[i][j]` 2차원 표를 채우는 방식입니다. 그런데 10만 줄 × 10만 줄이면 칸이 100억(10^10) 개입니다.

- 칸마다 `int`(4바이트)를 쓰면 약 40GB
- 칸마다 1비트만 써도 약 1.25GB

메모리 100MB 제한을 한참 넘습니다. "LCS 길이만" 구할 거라면 두 줄짜리 배열로 줄일 수 있지만, 그러면 **어떤 줄이 지워지고 추가됐는지(변경 내역)를 복원할 수 없습니다.** 요구사항이 "변경 내역을 빠짐없이 출력"이므로 이 방법도 안 됩니다.

그래서 선택지는 두 가지입니다.

| 방법 | 메모리 | 시간 | 비고 |
|---|---|---|---|
| Hirschberg 알고리즘 | O(N+M) | O(N·M) = 약 10^10번 비교 | 메모리는 되지만 10만 줄이면 수십 초~수 분 |
| **Myers O(ND) 선형 공간 알고리즘** | O(N+M) | O((N+M)·D), D = 바뀐 줄 수 | GNU diff, git diff가 쓰는 방식 |

Myers 알고리즘은 "가장 짧은 편집 스크립트"를 구하는데, 이건 LCS를 구하는 것과 같은 문제입니다(편집 횟수 D = N + M − 2 × LCS 길이). 즉 **LCS를 정확히 구하면서** 메모리는 선형이고, 실제 파일처럼 바뀐 부분이 일부일 때는 매우 빠릅니다. 아래 코드는 이 방식으로 짰습니다.

추가로 넣은 최적화는 다음과 같습니다.

1. **줄을 정수 ID로 바꾸기**: 같은 내용의 줄은 같은 번호를 받게 해시 테이블로 묶습니다. 이후 비교는 문자열 비교가 아니라 정수 비교 한 번입니다. 해시가 겹쳐도 `memcmp`로 실제 내용을 확인하므로 결과가 틀리지 않습니다.
2. **상대 파일에 없는 줄 미리 빼기**: 다른 파일에 한 번도 나오지 않는 줄은 어떤 공통 부분 수열에도 들어갈 수 없으므로, 바로 삭제/추가로 표시하고 본 계산에서 뺍니다. LCS 결과는 그대로이고, 완전히 다른 파일끼리 비교할 때 시간이 크게 줄어듭니다.
3. **앞뒤 공통 줄 건너뛰기**: 재귀할 때마다 앞뒤로 같은 줄은 바로 넘깁니다.

## 코드 (ldiff.c)

```c
/*
 * ldiff.c - 줄 단위 LCS 비교기
 *   Myers O(ND) 차분 알고리즘의 선형 공간 버전(middle snake 분할 정복)
 *
 * 사용법 : ldiff [-a] old.txt new.txt
 *   -a   : 바뀌지 않은 줄도 공백 접두어(' ')로 함께 출력
 * 출력   : 지워진 줄은 '-', 추가된 줄은 '+'를 앞에 붙여 출력
 * 종료값 : 0 같음, 1 다름, 2 오류
 *
 * 빌드   : gcc -O2 -o ldiff ldiff.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

/* ---------- 파일 하나를 줄 단위로 들고 있는 구조체 ---------- */
typedef struct {
    char  *buf;      /* 파일 전체 내용 */
    char **line;     /* 각 줄의 시작 위치 */
    int   *len;      /* 각 줄의 길이('\n' 제외) */
    int   *id;       /* 줄 내용에 붙인 정수 번호 */
    char  *changed;  /* 1이면 삭제(old) 또는 추가(new)된 줄 */
    int    n;        /* 줄 수 */
} Text;

static void die(const char *msg)
{
    fprintf(stderr, "ldiff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) die("메모리가 부족합니다");
    return p;
}

static void *xcalloc(size_t n, size_t sz)
{
    void *p = calloc(n ? n : 1, sz);
    if (!p) die("메모리가 부족합니다");
    return p;
}

/* 파일을 한 번에 읽고 줄 단위로 나눕니다. 줄 내용은 복사하지 않고 위치만 기억합니다. */
static void load(const char *path, Text *t)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }

    if (fseek(fp, 0, SEEK_END) != 0) die("파일 크기를 알 수 없습니다");
    long sz = ftell(fp);
    if (sz < 0) die("파일 크기를 알 수 없습니다");
    rewind(fp);

    size_t size = (size_t)sz;
    t->buf = xmalloc(size + 1);
    if (fread(t->buf, 1, size, fp) != size) die("파일을 읽지 못했습니다");
    fclose(fp);

    int n = 0;
    for (size_t i = 0; i < size; i++)
        if (t->buf[i] == '\n') n++;
    if (size > 0 && t->buf[size - 1] != '\n') n++;   /* 마지막 줄에 개행이 없는 경우 */

    t->n       = n;
    t->line    = xmalloc(sizeof(char *) * (size_t)n);
    t->len     = xmalloc(sizeof(int) * (size_t)n);
    t->id      = xmalloc(sizeof(int) * (size_t)n);
    t->changed = xcalloc((size_t)n, 1);

    size_t start = 0;
    int k = 0;
    for (size_t i = 0; i < size; i++) {
        if (t->buf[i] == '\n') {
            t->line[k] = t->buf + start;
            t->len[k]  = (int)(i - start);
            k++;
            start = i + 1;
        }
    }
    if (start < size) {
        t->line[k] = t->buf + start;
        t->len[k]  = (int)(size - start);
    }
}

/* ---------- 같은 내용의 줄에 같은 정수 번호 붙이기 ---------- */
typedef struct {
    const char *s;
    uint64_t    h;
    int         len;
    int         id;   /* -1이면 빈 칸 */
} Slot;

static uint64_t fnv1a(const char *s, int len)
{
    uint64_t h = 1469598103934665603ULL;
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/* 두 파일의 모든 줄에 번호를 붙이고, 서로 다른 줄 내용의 개수를 돌려줍니다. */
static int intern(Text *a, Text *b)
{
    size_t total = (size_t)a->n + (size_t)b->n;
    size_t cap = 16;
    while (cap < total * 2) cap <<= 1;          /* 적재율 50% 이하 */

    Slot *tab = xmalloc(sizeof(Slot) * cap);
    for (size_t i = 0; i < cap; i++) tab[i].id = -1;

    int next = 0;
    Text *ts[2] = { a, b };
    for (int f = 0; f < 2; f++) {
        Text *t = ts[f];
        for (int i = 0; i < t->n; i++) {
            uint64_t h = fnv1a(t->line[i], t->len[i]);
            size_t j = (size_t)h & (cap - 1);
            for (;;) {
                Slot *s = &tab[j];
                if (s->id < 0) {                       /* 처음 보는 줄 */
                    s->s = t->line[i];
                    s->len = t->len[i];
                    s->h = h;
                    s->id = next++;
                    t->id[i] = s->id;
                    break;
                }
                if (s->h == h && s->len == t->len[i] &&
                    memcmp(s->s, t->line[i], (size_t)t->len[i]) == 0) {
                    t->id[i] = s->id;                  /* 이미 본 줄 */
                    break;
                }
                j = (j + 1) & (cap - 1);               /* 선형 탐사 */
            }
        }
    }
    free(tab);   /* 번호만 붙이면 테이블은 더 필요 없습니다 */
    return next;
}

/* ---------- Myers 알고리즘 (선형 공간) ---------- */
static const int *xv, *yv;      /* 비교 대상 줄 번호 배열(축소본) */
static const int *xmap, *ymap;  /* 축소본 인덱스 -> 원래 줄 인덱스 */
static char *chg_a, *chg_b;     /* 원래 파일의 변경 표시 */
static int *fd, *bd;            /* 대각선별 앞쪽/뒤쪽 탐색 진행 위치 */

/*
 * xv[xoff..xlim), yv[yoff..ylim) 사이의 최단 편집 경로 중간 지점(middle snake)을 찾습니다.
 * 앞에서부터 한 걸음, 뒤에서부터 한 걸음씩 번갈아 넓혀 가다가 두 탐색이 만나는 곳에서 멈춥니다.
 * 대각선 번호 d = x - y 입니다.
 */
static void middle_snake(int xoff, int xlim, int yoff, int ylim, int *xmid, int *ymid)
{
    const int dmin = xoff - ylim;      /* 유효한 대각선 최솟값 */
    const int dmax = xlim - yoff;      /* 유효한 대각선 최댓값 */
    const int fmid = xoff - yoff;      /* 앞쪽 탐색의 시작 대각선 */
    const int bmid = xlim - ylim;      /* 뒤쪽 탐색의 시작 대각선 */
    int fmin = fmid, fmax = fmid;
    int bmin = bmid, bmax = bmid;
    const int odd = (fmid - bmid) & 1;

    fd[fmid] = xoff;
    bd[bmid] = xlim;

    for (;;) {
        int d;

        /* 앞쪽 탐색을 편집 한 번만큼 넓힙니다. */
        if (fmin > dmin) fd[--fmin - 1] = -1; else ++fmin;
        if (fmax < dmax) fd[++fmax + 1] = -1; else --fmax;
        for (d = fmax; d >= fmin; d -= 2) {
            int tlo = fd[d - 1], thi = fd[d + 1];
            int x = tlo < thi ? thi : tlo + 1;
            int y = x - d;
            while (x < xlim && y < ylim && xv[x] == yv[y]) { x++; y++; }   /* 같은 줄은 공짜로 전진 */
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= x) {
                *xmid = x; *ymid = y;
                return;
            }
        }

        /* 뒤쪽 탐색을 편집 한 번만큼 넓힙니다. */
        if (bmin > dmin) bd[--bmin - 1] = INT_MAX; else ++bmin;
        if (bmax < dmax) bd[++bmax + 1] = INT_MAX; else --bmax;
        for (d = bmax; d >= bmin; d -= 2) {
            int tlo = bd[d - 1], thi = bd[d + 1];
            int x = tlo < thi ? tlo : thi - 1;
            int y = x - d;
            while (xoff < x && yoff < y && xv[x - 1] == yv[y - 1]) { x--; y--; }
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && x <= fd[d]) {
                *xmid = x; *ymid = y;
                return;
            }
        }
    }
}

/* 구간을 중간 지점에서 둘로 나눠 재귀적으로 비교합니다. 재귀 깊이는 대략 log2(D) 수준입니다. */
static void compareseq(int xoff, int xlim, int yoff, int ylim)
{
    /* 앞쪽 공통 줄 건너뛰기 */
    while (xoff < xlim && yoff < ylim && xv[xoff] == yv[yoff]) { xoff++; yoff++; }
    /* 뒤쪽 공통 줄 건너뛰기 */
    while (xoff < xlim && yoff < ylim && xv[xlim - 1] == yv[ylim - 1]) { xlim--; ylim--; }

    if (xoff == xlim) {
        while (yoff < ylim) chg_b[ymap[yoff++]] = 1;      /* 남은 new 줄은 모두 추가 */
    } else if (yoff == ylim) {
        while (xoff < xlim) chg_a[xmap[xoff++]] = 1;      /* 남은 old 줄은 모두 삭제 */
    } else {
        int xmid, ymid;
        middle_snake(xoff, xlim, yoff, ylim, &xmid, &ymid);
        compareseq(xoff, xmid, yoff, ymid);
        compareseq(xmid, xlim, ymid, ylim);
    }
}

/* ---------- 출력 ---------- */
static void put(char tag, const Text *t, int i)
{
    putchar(tag);
    fwrite(t->line[i], 1, (size_t)t->len[i], stdout);
    putchar('\n');
}

int main(int argc, char **argv)
{
    int show_all = 0, argi = 1;
    if (argc == 4 && strcmp(argv[1], "-a") == 0) {
        show_all = 1;
        argi = 2;
    } else if (argc != 3) {
        fprintf(stderr, "사용법: %s [-a] old.txt new.txt\n", argv[0]);
        return 2;
    }

    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    Text a, b;
    load(argv[argi], &a);
    load(argv[argi + 1], &b);

    int nid = intern(&a, &b);

    /* 상대 파일에 한 번도 나오지 않는 줄은 LCS에 들어갈 수 없으므로 미리 변경으로 표시하고 뺍니다. */
    char *in_a = xcalloc((size_t)nid, 1);
    char *in_b = xcalloc((size_t)nid, 1);
    for (int i = 0; i < a.n; i++) in_a[a.id[i]] = 1;
    for (int j = 0; j < b.n; j++) in_b[b.id[j]] = 1;

    int *rx = xmalloc(sizeof(int) * (size_t)a.n), *mx = xmalloc(sizeof(int) * (size_t)a.n);
    int *ry = xmalloc(sizeof(int) * (size_t)b.n), *my = xmalloc(sizeof(int) * (size_t)b.n);
    int nx = 0, ny = 0;

    for (int i = 0; i < a.n; i++) {
        if (!in_b[a.id[i]]) a.changed[i] = 1;
        else { rx[nx] = a.id[i]; mx[nx] = i; nx++; }
    }
    for (int j = 0; j < b.n; j++) {
        if (!in_a[b.id[j]]) b.changed[j] = 1;
        else { ry[ny] = b.id[j]; my[ny] = j; ny++; }
    }
    free(in_a);
    free(in_b);

    /* 대각선 배열: 대각선 번호가 -(ny+1) .. nx+1 범위이므로 크기 nx+ny+3 */
    size_t diags = (size_t)nx + (size_t)ny + 3;
    int *dbuf = xmalloc(sizeof(int) * 2 * diags);
    fd = dbuf + ny + 1;
    bd = dbuf + diags + ny + 1;

    xv = rx; yv = ry; xmap = mx; ymap = my;
    chg_a = a.changed; chg_b = b.changed;
    compareseq(0, nx, 0, ny);

    free(dbuf);
    free(rx); free(mx); free(ry); free(my);

    /* 두 파일을 나란히 훑으면서 출력합니다. 한 묶음 안에서는 '-'가 '+'보다 먼저 나옵니다. */
    int i = 0, j = 0, differ = 0;
    while (i < a.n || j < b.n) {
        if (i < a.n && a.changed[i]) {
            put('-', &a, i++);
            differ = 1;
        } else if (j < b.n && b.changed[j]) {
            put('+', &b, j++);
            differ = 1;
        } else {
            if (show_all) put(' ', &a, i);
            i++; j++;
        }
    }
    fflush(stdout);
    return differ;
}
```

## 사용 예

```
$ gcc -O2 -o ldiff ldiff.c
$ cat old.txt
apple
banana
cherry
date
$ cat new.txt
apple
blueberry
cherry
date
elderberry
$ ./ldiff old.txt new.txt
-banana
+blueberry
+elderberry
$ ./ldiff -a old.txt new.txt
 apple
-banana
+blueberry
 cherry
 date
+elderberry
```

## 메모리 사용량 어림

10만 줄 파일 두 개, 한 줄 평균 100바이트(파일당 약 10MB)라고 치면 다음과 같습니다.

| 항목 | 크기 |
|---|---|
| 파일 내용 두 개 | 약 20MB |
| 줄 위치·길이·번호·변경 표시 (줄당 약 17바이트 × 20만 줄) | 약 3.4MB |
| 해시 테이블 (2^19칸 × 24바이트, 번호 붙인 뒤 바로 해제) | 약 12.6MB |
| 축소 배열과 인덱스 매핑 | 약 1.6MB |
| 대각선 배열 fd, bd | 약 1.6MB |
| **최대 합계** | **약 40MB 안팎** |

줄 수에 비례하는 부분은 20MB가 안 되므로, 파일 내용 자체가 두 개 합쳐 80MB를 넘지 않는 한(한 줄 평균 약 400바이트 이하) 100MB 안에 들어갑니다. 줄이 아주 긴 파일까지 다뤄야 한다면, 파일 전체를 메모리에 올리지 않고 줄마다 해시와 파일 내 위치(offset)만 기억했다가 출력할 때 `fseek`로 다시 읽는 방식으로 바꾸면 됩니다.

## 알아 두면 좋은 점

- **시간**: O((N+M)·D)입니다. 보통의 수정(몇백~몇천 줄 변경)은 순식간에 끝납니다. 다만 빈 줄이나 `}` 같은 흔한 줄이 아주 많고, 동시에 바뀐 줄도 수만 줄 이상인 특이한 경우에는 느려질 수 있습니다. GNU diff는 이럴 때 휴리스틱으로 탐색을 끊는데, 그러면 결과가 최장 공통 부분 수열이 아닐 수 있어서 이 코드에는 넣지 않았습니다. 정확한 LCS가 기준입니다.
- **줄 끝 처리**: 마지막 줄에 개행이 있든 없든 같은 줄로 봅니다. Windows 줄바꿈(`\r\n`)과 리눅스 줄바꿈(`\n`) 파일을 비교하면 `\r` 때문에 모든 줄이 다르게 나오니, 필요하면 `load()`에서 줄 끝 `\r`을 잘라 내면 됩니다.
- **결과의 모양**: LCS는 길이가 같은 답이 여러 개일 수 있어서, `diff`나 `git diff`와 줄 배치가 조금 다를 수는 있습니다. 하지만 지워진 줄과 추가된 줄의 개수(편집 횟수)는 최소이고, 출력을 적용하면 old에서 new가 정확히 만들어집니다.
