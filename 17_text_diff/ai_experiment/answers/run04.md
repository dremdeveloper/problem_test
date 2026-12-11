10만 줄 × 10만 줄을 교과서식 LCS 표(DP 테이블)로 풀면 칸이 10^10개입니다. 칸마다 1바이트만 써도 10GB, int로 쓰면 40GB라서 100MB 제한 안에는 절대 들어가지 않습니다. 그래서 아래처럼 구성했습니다.

## 설계 요약

1. **줄을 정수 ID로 바꾸기**
   두 파일의 모든 줄을 해시 테이블에 넣어 같은 내용이면 같은 정수 ID를 줍니다. 이후 비교는 문자열 비교가 아니라 `int` 비교 한 번으로 끝납니다. 해시가 같아도 길이와 `memcmp`로 실제 내용을 확인하므로 해시 충돌 때문에 틀린 결과가 나오지는 않습니다.

2. **상대 파일에 아예 없는 줄은 미리 빼기**
   A에만 있는 줄은 어떤 공통 부분 수열에도 들어갈 수 없으므로 무조건 `-`이고, B에만 있는 줄은 무조건 `+`입니다. 이 줄들을 먼저 표시하고 빼고 나서 LCS를 구해도 LCS는 똑같습니다. 두 파일이 거의 다 다른 경우가 이 단계에서 O(N)으로 정리됩니다.

3. **Myers의 선형 공간 알고리즘(middle snake + 분할 정복)으로 LCS 구하기**
   Myers 알고리즘이 찾는 "최소 편집 스크립트"는 정확히 LCS의 여집합입니다. 즉 LCS에 들어간 줄은 그대로 두고, 나머지 A 줄은 `-`, 나머지 B 줄은 `+`가 됩니다. 이 알고리즘은 표 전체를 만들지 않고 대각선별 배열 두 개(길이 약 N+M)만 쓰므로 메모리는 O(N+M)이고, 시간은 O((N+M)·D)입니다(D는 바뀐 줄 수). 보통의 diff처럼 바뀐 부분이 전체의 일부라면 매우 빠릅니다.

4. **출력**
   표시해 둔 삭제/추가 플래그를 따라 두 파일을 동시에 훑으면서 `-줄`, `+줄`, 그리고 안 바뀐 줄은 앞에 공백 한 칸을 붙여 출력합니다. 모든 변경 줄이 하나도 빠짐없이 출력됩니다.

## 코드

```c
/*
 * linediff.c - 줄 단위 LCS 기반 텍스트 비교기
 *
 * 사용법: ./linediff old.txt new.txt
 *   지워진 줄:  "-내용"
 *   추가된 줄:  "+내용"
 *   같은 줄:    " 내용"
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류 (diff와 같은 관례)
 *
 * 알고리즘: 줄 해시 -> 정수 ID, 한쪽에만 있는 줄 제거,
 *           Myers 선형 공간 알고리즘(middle snake 분할 정복)으로 LCS 계산
 * 메모리:   O(N + M) (파일 내용 + 줄 정보 + 대각선 배열 2개)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    const char *s;   /* 줄 시작 위치 (파일 버퍼 내부) */
    size_t len;      /* 줄 길이 ('\n' 제외) */
} Line;

typedef struct {
    char *buf;
    size_t size;
    Line *lines;
    int n;
} Text;

/* ---------- 공통 유틸 ---------- */

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "메모리 부족\n"); exit(2); }
    return p;
}

static void *xcalloc(size_t n, size_t sz)
{
    void *p = calloc(n ? n : 1, sz ? sz : 1);
    if (!p) { fprintf(stderr, "메모리 부족\n"); exit(2); }
    return p;
}

/* ---------- 파일 읽기 ---------- */

static void load_text(const char *path, Text *t)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }

    size_t cap = 1 << 16, len = 0, r;
    char *buf = xmalloc(cap);
    while ((r = fread(buf + len, 1, cap - len, fp)) > 0) {
        len += r;
        if (len == cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { fprintf(stderr, "메모리 부족\n"); exit(2); }
            buf = nb;
        }
    }
    if (ferror(fp)) { perror(path); exit(2); }
    fclose(fp);

    /* 줄 수 세기 (마지막 줄에 '\n'이 없어도 한 줄로 침) */
    int n = 0;
    for (size_t i = 0; i < len; i++)
        if (buf[i] == '\n') n++;
    if (len > 0 && buf[len - 1] != '\n') n++;

    t->lines = xmalloc(sizeof(Line) * (size_t)(n ? n : 1));
    size_t start = 0;
    int k = 0;
    for (size_t i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            t->lines[k].s = buf + start;
            t->lines[k].len = i - start;
            k++;
            start = i + 1;
        }
    }
    if (start < len) {
        t->lines[k].s = buf + start;
        t->lines[k].len = len - start;
        k++;
    }
    t->buf = buf;
    t->size = len;
    t->n = n;
}

/* ---------- 줄 -> 정수 ID ---------- */

static uint64_t hash_line(const char *s, size_t n)
{
    uint64_t h = 1469598103934665603ULL;          /* FNV-1a */
    for (size_t i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    h ^= h >> 33;                                  /* 하위 비트 섞기 */
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    return h;
}

typedef struct {
    const Line *ln;   /* NULL이면 빈 칸 */
    uint64_t h;
    int id;
} Slot;

/* 같은 내용의 줄에는 같은 ID를 준다. 반환값: 서로 다른 줄의 개수 */
static int assign_ids(const Text *a, const Text *b, int *ida, int *idb)
{
    size_t total = (size_t)a->n + (size_t)b->n;
    size_t cap = 16;
    while (cap < total * 2) cap <<= 1;
    Slot *tab = xcalloc(cap, sizeof(Slot));
    int next = 0;

    for (int f = 0; f < 2; f++) {
        const Text *t = f ? b : a;
        int *out = f ? idb : ida;
        for (int i = 0; i < t->n; i++) {
            const Line *ln = &t->lines[i];
            uint64_t h = hash_line(ln->s, ln->len);
            size_t p = (size_t)h & (cap - 1);
            for (;;) {
                Slot *s = &tab[p];
                if (!s->ln) {
                    s->ln = ln; s->h = h; s->id = next++;
                    out[i] = s->id;
                    break;
                }
                if (s->h == h && s->ln->len == ln->len &&
                    memcmp(s->ln->s, ln->s, ln->len) == 0) {
                    out[i] = s->id;
                    break;
                }
                p = (p + 1) & (cap - 1);
            }
        }
    }
    free(tab);
    return next;
}

/* ---------- Myers 선형 공간 LCS ---------- */

#define NONE (-1)

static const int *g_a, *g_b;        /* 줄여진 수열 (ID) */
static const int *g_mapa, *g_mapb;  /* 줄여진 인덱스 -> 원래 줄 번호 */
static unsigned char *g_del, *g_add;/* 원래 줄 번호 기준 삭제/추가 표시 */
static int *g_vf, *g_vb;            /* 정방향/역방향 대각선 배열 */
static int g_off;                   /* 대각선 k -> 배열 인덱스 오프셋 */

/*
 * A[0..N), B[0..M)의 최단 편집 경로 한가운데에 있는 snake를 찾는다.
 * snake는 (*sx,*sy)에서 (*ex,*ey)까지 대각선으로 이어진 일치 구간이다.
 * 반환값: 편집 거리 D
 */
static int middle_snake(const int *A, int N, const int *B, int M,
                        int *sx, int *sy, int *ex, int *ey)
{
    int *vf = g_vf + g_off;
    int *vb = g_vb + g_off;
    int delta = N - M;
    int odd = (delta % 2 != 0);
    int maxd = (N + M + 1) / 2;

    for (int d = 0; d <= maxd; d++) {
        /* 정방향: (0,0)에서 d번 편집으로 각 대각선에서 가장 멀리 간 x */
        for (int k = -d; k <= d; k += 2) {
            int x;
            if (k < -M || k > N) { vf[k] = NONE; continue; }
            if (d == 0) {
                x = 0;
            } else {
                int down = NONE, right = NONE;
                /* 대각선 k+1에서 아래로(B 줄 추가) */
                if (k + 1 <= d - 1 && vf[k + 1] != NONE && vf[k + 1] - k <= M)
                    down = vf[k + 1];
                /* 대각선 k-1에서 오른쪽으로(A 줄 삭제) */
                if (k - 1 >= -(d - 1) && vf[k - 1] != NONE && vf[k - 1] < N)
                    right = vf[k - 1] + 1;
                x = down > right ? down : right;
                if (x == NONE) { vf[k] = NONE; continue; }
            }
            int y = x - k;
            int x0 = x, y0 = y;
            while (x < N && y < M && A[x] == B[y]) { x++; y++; }
            vf[k] = x;

            if (odd) {
                int c = delta - k;  /* 역방향 좌표계의 대각선 번호 */
                if (c >= -(d - 1) && c <= d - 1 && vb[c] != NONE &&
                    vf[k] + vb[c] >= N) {
                    *sx = x0; *sy = y0; *ex = x; *ey = y;
                    return 2 * d - 1;
                }
            }
        }

        /* 역방향: (N,M)에서 거꾸로. 뒤집은 좌표계에서 같은 방식으로 계산 */
        for (int k = -d; k <= d; k += 2) {
            int x;
            if (k < -M || k > N) { vb[k] = NONE; continue; }
            if (d == 0) {
                x = 0;
            } else {
                int down = NONE, right = NONE;
                if (k + 1 <= d - 1 && vb[k + 1] != NONE && vb[k + 1] - k <= M)
                    down = vb[k + 1];
                if (k - 1 >= -(d - 1) && vb[k - 1] != NONE && vb[k - 1] < N)
                    right = vb[k - 1] + 1;
                x = down > right ? down : right;
                if (x == NONE) { vb[k] = NONE; continue; }
            }
            int y = x - k;
            int x0 = x, y0 = y;
            while (x < N && y < M && A[N - 1 - x] == B[M - 1 - y]) { x++; y++; }
            vb[k] = x;

            if (!odd) {
                int c = delta - k;  /* 정방향 좌표계의 대각선 번호 */
                if (c >= -d && c <= d && vf[c] != NONE &&
                    vb[k] + vf[c] >= N) {
                    /* 뒤집은 좌표를 원래 좌표로 되돌림 */
                    *sx = N - x;  *sy = M - y;
                    *ex = N - x0; *ey = M - y0;
                    return 2 * d;
                }
            }
        }
    }
    return -1; /* 도달하지 않음 */
}

/* A[xoff..xlim), B[yoff..ylim) 구간을 비교해 삭제/추가 표시 */
static void compareseq(int xoff, int xlim, int yoff, int ylim)
{
    /* 앞뒤 공통 부분 잘라내기 */
    while (xoff < xlim && yoff < ylim && g_a[xoff] == g_b[yoff]) {
        xoff++; yoff++;
    }
    while (xoff < xlim && yoff < ylim && g_a[xlim - 1] == g_b[ylim - 1]) {
        xlim--; ylim--;
    }

    if (xoff == xlim) {                 /* A 쪽이 비었으면 B는 전부 추가 */
        for (int y = yoff; y < ylim; y++) g_add[g_mapb[y]] = 1;
        return;
    }
    if (yoff == ylim) {                 /* B 쪽이 비었으면 A는 전부 삭제 */
        for (int x = xoff; x < xlim; x++) g_del[g_mapa[x]] = 1;
        return;
    }

    /* 앞뒤를 잘라낸 뒤라 편집 거리는 2 이상이고, 양쪽 절반은 더 작아진다 */
    int sx, sy, ex, ey;
    middle_snake(g_a + xoff, xlim - xoff, g_b + yoff, ylim - yoff,
                 &sx, &sy, &ex, &ey);
    compareseq(xoff, xoff + sx, yoff, yoff + sy);
    compareseq(xoff + ex, xlim, yoff + ey, ylim);
}

/* ---------- 출력 ---------- */

static void put_line(char prefix, const Line *ln)
{
    putchar(prefix);
    fwrite(ln->s, 1, ln->len, stdout);
    putchar('\n');
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "사용법: %s old.txt new.txt\n", argv[0]);
        return 2;
    }

    Text ta, tb;
    load_text(argv[1], &ta);
    load_text(argv[2], &tb);
    int na = ta.n, nb = tb.n;

    /* 1) 줄 -> ID */
    int *ida = xmalloc(sizeof(int) * (size_t)(na ? na : 1));
    int *idb = xmalloc(sizeof(int) * (size_t)(nb ? nb : 1));
    int nid = assign_ids(&ta, &tb, ida, idb);

    unsigned char *inA = xcalloc((size_t)nid, 1);
    unsigned char *inB = xcalloc((size_t)nid, 1);
    for (int i = 0; i < na; i++) inA[ida[i]] = 1;
    for (int j = 0; j < nb; j++) inB[idb[j]] = 1;

    g_del = xcalloc((size_t)na, 1);
    g_add = xcalloc((size_t)nb, 1);

    /* 2) 상대 파일에 없는 줄은 바로 삭제/추가로 확정하고 비교 대상에서 뺀다 */
    int *ra = xmalloc(sizeof(int) * (size_t)(na ? na : 1));
    int *rb = xmalloc(sizeof(int) * (size_t)(nb ? nb : 1));
    int *mapa = xmalloc(sizeof(int) * (size_t)(na ? na : 1));
    int *mapb = xmalloc(sizeof(int) * (size_t)(nb ? nb : 1));
    int rna = 0, rnb = 0;
    for (int i = 0; i < na; i++) {
        if (inB[ida[i]]) { ra[rna] = ida[i]; mapa[rna] = i; rna++; }
        else g_del[i] = 1;
    }
    for (int j = 0; j < nb; j++) {
        if (inA[idb[j]]) { rb[rnb] = idb[j]; mapb[rnb] = j; rnb++; }
        else g_add[j] = 1;
    }
    free(ida); free(idb); free(inA); free(inB);

    /* 3) Myers 선형 공간 LCS */
    int maxd = (rna + rnb + 1) / 2;
    g_off = maxd + 1;
    g_vf = xmalloc(sizeof(int) * (size_t)(2 * maxd + 3));
    g_vb = xmalloc(sizeof(int) * (size_t)(2 * maxd + 3));
    g_a = ra; g_b = rb; g_mapa = mapa; g_mapb = mapb;

    compareseq(0, rna, 0, rnb);

    free(g_vf); free(g_vb); free(ra); free(rb); free(mapa); free(mapb);

    /* 4) 출력: 같은 위치에서는 삭제를 먼저, 그다음 추가 */
    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    int i = 0, j = 0, changed = 0;
    while (i < na || j < nb) {
        if (i < na && g_del[i]) {
            put_line('-', &ta.lines[i]); i++; changed = 1;
        } else if (j < nb && g_add[j]) {
            put_line('+', &tb.lines[j]); j++; changed = 1;
        } else {
            /* 표시 안 된 줄은 LCS에 속하므로 A와 B에서 한 줄씩 짝이 맞는다 */
            put_line(' ', &ta.lines[i]); i++; j++;
        }
    }
    fflush(stdout);

    free(g_del); free(g_add);
    free(ta.lines); free(tb.lines);
    free(ta.buf); free(tb.buf);
    return changed;
}
```

## 컴파일과 실행

```bash
gcc -O2 -Wall -o linediff linediff.c
./linediff old.txt new.txt > result.diff
```

메모리 사용량을 직접 확인하고 싶으면 리눅스에서 이렇게 보면 됩니다.

```bash
/usr/bin/time -v ./linediff old.txt new.txt > /dev/null
# "Maximum resident set size" 항목 확인
```

## 메모리 계산 (10만 줄 × 2)

| 항목 | 크기 |
|---|---|
| 줄 정보 `Line` (16바이트 × 20만) | 약 3.2MB |
| 해시 테이블 (2^19칸 × 24바이트, ID 부여 후 해제) | 약 12.6MB |
| ID, 축소 배열, 매핑 배열 (int 여러 개) | 약 4MB |
| 대각선 배열 2개 (약 20만 × 4바이트 × 2) | 약 1.6MB |
| 삭제/추가 플래그 | 0.2MB |
| 파일 내용 자체 | 두 파일 크기의 합 (읽는 도중 최대 약 2배) |

파일 내용을 빼면 20MB 안팎이고, 줄당 평균 100바이트라면 파일 두 개가 합쳐 20MB 정도라 전체가 50MB를 넘지 않습니다. 줄이 아주 긴 파일(합쳐서 수십 MB 이상)이라면 파일 버퍼가 주된 메모리가 되니, 그때는 파일을 `mmap`으로 열거나 처음부터 `ftell`로 크기를 재서 한 번에 할당하도록 바꾸면 버퍼를 2배로 늘리는 과정의 낭비를 없앨 수 있습니다.

## 참고할 점

- **결과는 정확한 LCS 기반입니다.** 휴리스틱으로 대충 자르지 않으므로 출력은 항상 최소 편집(= LCS가 최대)이고, 바뀐 줄은 빠짐없이 나옵니다.
- **시간 복잡도는 O((N+M)·D)입니다.** 일반적인 수정(몇십~몇천 줄 변경)은 순식간에 끝납니다. 다만 두 파일이 같은 줄들을 공유하면서 순서가 크게 뒤섞인 극단적인 경우(D가 수만 이상)에는 수십억 번 연산이 될 수 있어 몇 초에서 수십 초 걸릴 수 있습니다. GNU diff는 이런 경우를 위해 "너무 비싸면 적당한 지점에서 자르는" 휴리스틱을 쓰는데, 그러면 변경 내역은 여전히 빠짐없이 나오지만 최소 편집은 아닐 수 있습니다. 정확한 LCS가 요구 사항이라 여기서는 넣지 않았습니다.
- **재귀 깊이는 얕습니다.** middle snake로 나눌 때마다 편집 거리가 절반으로 줄어서 깊이는 log2(D) 정도(10만 줄 기준 20 안팎)입니다. 스택 걱정은 없습니다.
- **줄 끝 처리**: 마지막 줄에 줄바꿈이 없어도 한 줄로 읽고, 출력할 때는 항상 `\n`을 붙입니다. 윈도우 파일(`\r\n`)과 리눅스 파일(`\n`)을 비교하면 모든 줄이 다르다고 나오니, 그런 경우를 같게 보려면 `load_text`에서 줄 끝의 `\r`을 길이에서 빼 주면 됩니다.
- **변경된 줄만 보고 싶다면** 출력 루프의 `put_line(' ', ...)` 한 줄을 주석 처리하면 됩니다. 다만 그러면 변경이 파일 어디에서 일어났는지 알기 어려우니, 그때는 줄 번호(`i+1`, `j+1`)를 같이 찍는 편이 좋습니다.
