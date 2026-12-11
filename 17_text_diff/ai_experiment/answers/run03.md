## 먼저, 교과서식 LCS 표로는 안 되는 이유

LCS를 배울 때 보는 `dp[i][j]` 2차원 표를 10만 줄 × 10만 줄에 그대로 쓰면 칸이 100억 개입니다.

- `int`로 잡으면 약 40GB
- 칸마다 1비트로 줄여도 약 1.25GB

어느 쪽이든 100MB 제한을 훨씬 넘습니다. 그래서 "LCS를 정확히 구하되 메모리는 선형으로만 쓰는" 방법이 필요합니다. 아래 코드는 다음 다섯 단계로 이 문제를 풉니다.

1. **줄을 해시로 바꾸기**: 파일 내용을 메모리에 올리지 않고, 한 글자씩 읽으면서 줄마다 128비트(64비트 해시 두 개) 지문만 저장합니다. 그래서 파일 크기가 수백 MB여도 메모리 사용량은 줄 수에만 비례합니다.
2. **해시를 정수 ID로 바꾸기**: 같은 내용의 줄은 같은 번호를 받으므로, 이후 줄 비교는 정수 비교 한 번으로 끝납니다.
3. **상대 파일에 아예 없는 줄은 미리 확정하기**: A에만 있는 줄은 LCS에 들어갈 수 없으므로 바로 `-`로 표시하고 비교 대상에서 뺍니다(B도 마찬가지로 `+`). 이렇게 빼도 LCS는 달라지지 않습니다. 두 파일이 통째로 다를 때처럼 최악에 가까운 입력이 이 단계에서 거의 다 정리됩니다.
4. **Myers 알고리즘 + 선형 공간 분할(middle snake)**: 남은 줄에 대해 최소 편집 거리, 즉 LCS를 구합니다. GNU diff가 쓰는 것과 같은 방식입니다. 메모리는 대각선 배열 두 개(O(N+M))만 쓰고, 시간은 O((N+M)·D)입니다(D는 바뀐 줄 수). 바뀐 줄이 적을수록 빠릅니다.
5. **출력**: 두 파일을 처음부터 다시 순서대로 읽으면서 `-`, `+`, 공통 줄을 출력합니다. 모든 변경 줄이 빠짐없이 나옵니다.

## 코드 (ldiff.c)

```c
/*
 * ldiff.c - 줄 단위 LCS 비교기
 *   - 지워진 줄: "-" 접두어, 추가된 줄: "+" 접두어, 공통 줄: " " 접두어
 *   - Myers O(ND) 알고리즘 + 선형 공간 분할(middle snake)
 *   - 파일 내용은 메모리에 올리지 않고 줄마다 128비트 해시만 보관
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff [-q] 원본파일 새파일
 *        -q : 공통 줄은 숨기고 +/- 줄만 출력
 * 종료 코드: 0 = 같음, 1 = 다름, 2 = 오류 (diff와 같은 규칙)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

typedef struct { uint64_t h1, h2; } LineHash;
typedef struct { uint64_t h1, h2; int id; } Entry;

/* ---------- 공통 유틸 ---------- */

static void die(const char *msg)
{
    fprintf(stderr, "ldiff: %s\n", msg);
    exit(2);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) die("메모리 부족");
    return p;
}

static void *xcalloc(size_t n, size_t sz)
{
    void *p = calloc(n ? n : 1, sz);
    if (!p) die("메모리 부족");
    return p;
}

static FILE *xfopen(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }
    setvbuf(fp, NULL, _IOFBF, 1 << 16);
    return fp;
}

/* ---------- 1단계: 줄마다 128비트 해시 계산 ---------- */

#define H1_INIT 1469598103934665603ULL   /* FNV-1a offset basis */
#define H2_INIT 0x9E3779B97F4A7C15ULL

static LineHash *read_hashes(const char *path, int *out_n)
{
    FILE *fp = xfopen(path);
    size_t cap = 4096, n = 0;
    LineHash *arr = xmalloc(cap * sizeof *arr);
    uint64_t h1 = H1_INIT, h2 = H2_INIT, len = 0;

    for (;;) {
        int c = getc(fp);

        if (c == EOF && len == 0)        /* 파일 끝, 남은 줄 없음 */
            break;

        if (c == '\n' || c == EOF) {     /* 한 줄 끝 (마지막 줄에 개행이 없어도 처리) */
            if (n == cap) {
                LineHash *tmp;
                cap *= 2;
                tmp = realloc(arr, cap * sizeof *arr);
                if (!tmp) die("메모리 부족");
                arr = tmp;
            }
            if (n >= (size_t)INT_MAX / 2) die("줄이 너무 많습니다");
            arr[n].h1 = h1 ^ len;
            arr[n].h2 = h2 ^ (len * 0xff51afd7ed558ccdULL);
            n++;
            h1 = H1_INIT; h2 = H2_INIT; len = 0;
            if (c == EOF) break;
            continue;
        }

        /* 서로 다른 두 해시를 동시에 계산 (충돌 확률을 사실상 0으로) */
        h1 ^= (unsigned char)c;
        h1 *= 1099511628211ULL;                        /* FNV-1a */
        h2 = (h2 ^ (unsigned char)c) * 0xC2B2AE3D27D4EB4FULL;
        h2 ^= h2 >> 29;
        len++;
    }

    if (ferror(fp)) { perror(path); exit(2); }
    fclose(fp);
    *out_n = (int)n;
    return arr;
}

/* ---------- 2단계: 해시 → 정수 ID (열린 주소법 해시 테이블) ---------- */

static int get_id(Entry *t, size_t mask, LineHash h, int *next_id)
{
    size_t p = (size_t)(h.h1 ^ (h.h2 >> 7)) & mask;
    while (t[p].id >= 0) {
        if (t[p].h1 == h.h1 && t[p].h2 == h.h2)
            return t[p].id;
        p = (p + 1) & mask;
    }
    t[p].h1 = h.h1;
    t[p].h2 = h.h2;
    t[p].id = (*next_id)++;
    return t[p].id;
}

/* ---------- 4단계: Myers 알고리즘 (선형 공간) ---------- */

static const int *xv, *yv;        /* 비교할 줄 ID 배열 (A, B) */
static const int *xmap, *ymap;    /* 압축된 인덱스 → 원래 줄 번호 */
static int *fd, *bd;              /* 대각선(k = x - y)별 최대 도달 x, 음수 인덱스 허용 */
static unsigned char *del_a;      /* del_a[i] = 1 : A의 i번째 줄 삭제 */
static unsigned char *ins_b;      /* ins_b[j] = 1 : B의 j번째 줄 추가 */

/*
 * A[xoff, xlim) 와 B[yoff, ylim) 사이 최단 편집 경로의 중간 지점(middle snake)을
 * 앞쪽과 뒤쪽에서 동시에 탐색해 찾는다. 찾은 지점을 *mx, *my 에 돌려준다.
 */
static void find_middle(int xoff, int xlim, int yoff, int ylim, int *mx, int *my)
{
    const int dmin = xoff - ylim;
    const int dmax = xlim - yoff;
    const int fmid = xoff - yoff;
    const int bmid = xlim - ylim;
    int fmin = fmid, fmax = fmid;
    int bmin = bmid, bmax = bmid;
    const int odd = (fmid - bmid) & 1;

    fd[fmid] = xoff;
    bd[bmid] = xlim;

    for (;;) {
        int d;

        /* 앞쪽 탐색: 편집 횟수를 하나 늘린다 */
        if (fmin > dmin) fd[--fmin - 1] = -1; else ++fmin;
        if (fmax < dmax) fd[++fmax + 1] = -1; else --fmax;
        for (d = fmax; d >= fmin; d -= 2) {
            int x, y;
            int tlo = fd[d - 1], thi = fd[d + 1];
            int x0 = tlo < thi ? thi : tlo + 1;
            for (x = x0, y = x0 - d;
                 x < xlim && y < ylim && xv[x] == yv[y];
                 x++, y++)
                ;
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= fd[d]) {
                *mx = x; *my = y;
                return;
            }
        }

        /* 뒤쪽 탐색 */
        if (bmin > dmin) bd[--bmin - 1] = INT_MAX; else ++bmin;
        if (bmax < dmax) bd[++bmax + 1] = INT_MAX; else --bmax;
        for (d = bmax; d >= bmin; d -= 2) {
            int x, y;
            int tlo = bd[d - 1], thi = bd[d + 1];
            int x0 = tlo < thi ? tlo : thi - 1;
            for (x = x0, y = x0 - d;
                 xoff < x && yoff < y && xv[x - 1] == yv[y - 1];
                 x--, y--)
                ;
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && bd[d] <= fd[d]) {
                *mx = x; *my = y;
                return;
            }
        }
    }
}

static void compareseq(int xoff, int xlim, int yoff, int ylim)
{
    /* 앞뒤로 같은 줄은 먼저 걷어낸다 */
    while (xoff < xlim && yoff < ylim && xv[xoff] == yv[yoff]) {
        xoff++; yoff++;
    }
    while (xoff < xlim && yoff < ylim && xv[xlim - 1] == yv[ylim - 1]) {
        xlim--; ylim--;
    }

    if (xoff == xlim) {                 /* A 쪽이 비었으면 B의 나머지는 모두 추가 */
        while (yoff < ylim) ins_b[ymap[yoff++]] = 1;
    } else if (yoff == ylim) {          /* B 쪽이 비었으면 A의 나머지는 모두 삭제 */
        while (xoff < xlim) del_a[xmap[xoff++]] = 1;
    } else {
        int mx, my;
        find_middle(xoff, xlim, yoff, ylim, &mx, &my);
        compareseq(xoff, mx, yoff, my);   /* 왼쪽 위 절반 */
        compareseq(mx, xlim, my, ylim);   /* 오른쪽 아래 절반 */
    }
}

/* ---------- 5단계: 출력용 줄 복사/건너뛰기 ---------- */

static void copy_line(FILE *in, FILE *out)
{
    int c;
    while ((c = getc(in)) != EOF && c != '\n')
        putc(c, out);
    putc('\n', out);
}

static void skip_line(FILE *in)
{
    int c;
    while ((c = getc(in)) != EOF && c != '\n')
        ;
}

/* ---------- main ---------- */

int main(int argc, char **argv)
{
    int show_common = 1, argi = 1;
    const char *path_a, *path_b;
    int na, nb, nid = 0, n = 0, m = 0, i, j, changed = 0;
    LineHash *ha, *hb;
    Entry *table;
    size_t cap, k, dsz;
    int *ida, *idb, *cx, *cy, *mx, *my, *fbuf, *bbuf;
    unsigned char *in_a, *in_b;
    FILE *fa, *fb;

    if (argc == 4 && strcmp(argv[1], "-q") == 0) {
        show_common = 0;
        argi = 2;
    } else if (argc != 3) {
        fprintf(stderr, "사용법: %s [-q] 원본파일 새파일\n", argv[0]);
        return 2;
    }
    path_a = argv[argi];
    path_b = argv[argi + 1];

    /* 1단계 */
    ha = read_hashes(path_a, &na);
    hb = read_hashes(path_b, &nb);

    /* 2단계 */
    cap = 16;
    while (cap < 2 * ((size_t)na + (size_t)nb)) cap <<= 1;
    table = xmalloc(cap * sizeof *table);
    for (k = 0; k < cap; k++) table[k].id = -1;

    ida = xmalloc((size_t)na * sizeof *ida);
    idb = xmalloc((size_t)nb * sizeof *idb);
    for (i = 0; i < na; i++) ida[i] = get_id(table, cap - 1, ha[i], &nid);
    for (j = 0; j < nb; j++) idb[j] = get_id(table, cap - 1, hb[j], &nid);
    free(table); free(ha); free(hb);

    /* 3단계: 상대 파일에 한 번도 나오지 않는 줄은 바로 확정 */
    in_a = xcalloc((size_t)nid, 1);
    in_b = xcalloc((size_t)nid, 1);
    for (i = 0; i < na; i++) in_a[ida[i]] = 1;
    for (j = 0; j < nb; j++) in_b[idb[j]] = 1;

    del_a = xcalloc((size_t)na, 1);
    ins_b = xcalloc((size_t)nb, 1);
    cx = xmalloc((size_t)na * sizeof *cx);
    mx = xmalloc((size_t)na * sizeof *mx);
    cy = xmalloc((size_t)nb * sizeof *cy);
    my = xmalloc((size_t)nb * sizeof *my);

    for (i = 0; i < na; i++) {
        if (!in_b[ida[i]]) del_a[i] = 1;
        else { cx[n] = ida[i]; mx[n] = i; n++; }
    }
    for (j = 0; j < nb; j++) {
        if (!in_a[idb[j]]) ins_b[j] = 1;
        else { cy[m] = idb[j]; my[m] = j; m++; }
    }
    free(ida); free(idb); free(in_a); free(in_b);

    /* 4단계: 대각선 번호 범위는 [-m-1, n+1] 이므로 n+m+3 칸 */
    dsz = (size_t)n + (size_t)m + 3;
    fbuf = xmalloc(dsz * sizeof *fbuf);
    bbuf = xmalloc(dsz * sizeof *bbuf);
    fd = fbuf + m + 1;
    bd = bbuf + m + 1;
    xv = cx; yv = cy; xmap = mx; ymap = my;

    compareseq(0, n, 0, m);

    free(fbuf); free(bbuf); free(cx); free(cy); free(mx); free(my);

    /* 5단계: 두 파일을 다시 처음부터 읽으며 출력 */
    fa = xfopen(path_a);
    fb = xfopen(path_b);
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);

    i = 0; j = 0;
    while (i < na || j < nb) {
        if (i < na && del_a[i]) {
            putchar('-'); copy_line(fa, stdout); i++; changed = 1;
        } else if (j < nb && ins_b[j]) {
            putchar('+'); copy_line(fb, stdout); j++; changed = 1;
        } else {
            if (i >= na || j >= nb) die("내부 오류: 공통 줄 짝이 맞지 않습니다");
            if (show_common) { putchar(' '); copy_line(fa, stdout); }
            else skip_line(fa);
            skip_line(fb);
            i++; j++;
        }
    }

    fclose(fa); fclose(fb);
    free(del_a); free(ins_b);
    fflush(stdout);
    return changed ? 1 : 0;
}
```

## 실행 예

```
$ cat old.txt          $ cat new.txt
apple                  apple
banana                 blueberry
cherry                 cherry
date                   date
                       elderberry

$ ./ldiff old.txt new.txt
 apple
-banana
+blueberry
 cherry
 date
+elderberry

$ ./ldiff -q old.txt new.txt
-banana
+blueberry
+elderberry
```

## 메모리 사용량 (두 파일 모두 10만 줄일 때)

| 항목 | 크기 |
|---|---|
| 줄 해시 배열 (16바이트 × 20만 줄, realloc 여유 포함) | 약 3~6MB |
| 해시 테이블 (2^19칸 × 24바이트) | 약 12.6MB |
| 줄 ID, 압축 배열, 인덱스 매핑 | 약 2.4MB |
| Myers 대각선 배열 2개 | 약 1.6MB |
| 삭제/추가 표시 | 약 0.2MB |
| **최대치 합계** | **약 20MB 안팎** |

파일 내용을 메모리에 올리지 않기 때문에 줄 하나가 아무리 길어도, 파일이 수백 MB여도 이 숫자는 거의 그대로입니다. 100MB 제한에 넉넉하게 들어갑니다.

## 알아 두면 좋은 점

- **결과는 정확한 LCS입니다.** 빠르게 하려고 근사(휴리스틱)를 쓰지 않았기 때문에, 출력되는 `-`/`+` 줄 수의 합은 항상 최소 편집 거리(= 두 파일 줄 수 합 − 2 × LCS 길이)와 같습니다.
- **해시 충돌에 대해**: 줄을 직접 비교하지 않고 128비트 해시로 비교합니다. 줄 20만 개에서 서로 다른 두 줄의 해시가 우연히 같을 확률은 대략 10^-28 수준이라 실무에서는 무시해도 됩니다. 그래도 바이트 단위로 완전히 엄밀해야 한다면, 파일을 메모리에 올려 `memcmp`로 비교하는 방식으로 바꾸면 됩니다(대신 파일 크기만큼 메모리가 더 듭니다).
- **시간**: Myers 알고리즘은 O((N+M)·D)라서, 바뀐 줄이 적은 일반적인 경우에는 10만 줄도 순식간에 끝납니다. 3단계 덕분에 "두 파일이 완전히 다름" 같은 경우도 빠릅니다. 다만 같은 줄이 여기저기 반복되면서 바뀐 줄도 많은 악의적인 입력에서는 몇 초에서 수십 초까지 걸릴 수 있습니다. 정확한 LCS를 요구하는 이상 이 최악의 경우는 피하기 어렵습니다. GNU diff는 이럴 때 휴리스틱으로 조금 덜 최적인 결과를 내고 빨리 끝내는 옵션을 둡니다.
- **줄 끝 처리**: 마지막 줄에 개행이 없어도 한 줄로 셉니다. 대신 `"abc"`(개행 없음)와 `"abc\n"`은 같은 줄로 취급합니다. 윈도우(`\r\n`)와 리눅스(`\n`) 파일을 섞어 비교하면 `\r` 때문에 모든 줄이 다르게 나오니, 필요하면 해시 계산 때 `\r`을 건너뛰도록 한 줄 추가하면 됩니다.
- **출력 순서**: 바뀐 구간 안에서는 `-` 줄이 먼저, `+` 줄이 나중에 나옵니다(diff -u와 같은 순서).
- 비교하는 도중에 파일이 바뀌면 안 됩니다. 출력할 때 파일을 다시 읽기 때문입니다.
