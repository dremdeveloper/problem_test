## 먼저 짚어야 할 점: 일반 LCS 표로는 메모리 조건을 못 맞춥니다

교과서식 LCS는 `(n+1) x (m+1)` 크기의 DP 표를 만든 뒤 역추적해서 편집 내역을 복원합니다. 그런데 10만 줄 x 10만 줄이면 칸이 100억 개이고, `int`(4바이트)로 잡으면 약 40GB, 비트 하나씩만 써도 약 1.25GB가 필요합니다. 100MB 제한 안에서는 불가능합니다.

그렇다고 LCS **길이**만 구하는 "2줄 DP"(행 두 개만 유지)로 바꾸면 메모리는 줄지만 **어떤 줄이 지워지고 추가됐는지(역추적 정보)를 잃어버립니다.** "변경 내역을 빠짐없이 출력"해야 하므로 이것도 답이 아닙니다.

그래서 **Hirschberg 알고리즘**을 씁니다. 핵심 아이디어는 이렇습니다.

1. 파일 A를 가운데 줄 `mid`에서 반으로 자릅니다.
2. A의 앞 절반과 B 전체에 대해 **앞에서부터** LCS 길이 한 행(`L1[j]`)을 구합니다.
3. A의 뒤 절반과 B 전체에 대해 **뒤에서부터** LCS 길이 한 행(`L2[j]`)을 구합니다.
4. `L1[k] + L2[k]`가 최대가 되는 `k`가 최적 경로가 A의 `mid` 줄을 지나는 B 쪽 위치입니다.
5. 문제를 `(A 앞 절반, B[0..k))`와 `(A 뒤 절반, B[k..m))` 두 개로 쪼개 재귀로 풉니다.

이렇게 하면 DP 행 두 개(각 m+1칸)만 있으면 되므로 추가 메모리는 **O(m)**, 약 0.8MB 수준이고, 시간은 O(n·m)으로 일반 LCS의 약 2배입니다. 재귀 깊이도 log2(10만) ≈ 17 정도라 스택 걱정이 없습니다.

추가로 실용적인 최적화 두 가지를 넣었습니다.

- **줄을 정수 ID로 바꾸기(interning)**: 같은 내용의 줄은 같은 번호를 받도록 해시 테이블로 변환합니다. DP 안쪽 루프에서 `strcmp` 대신 정수 비교만 하므로 훨씬 빠릅니다. 해시가 같아도 실제 문자열을 `strcmp`로 한 번 더 확인하므로 해시 충돌로 결과가 틀어지지 않습니다.
- **공통 앞부분, 뒷부분 잘라내기**: 실제 파일 비교는 대부분 앞뒤가 같고 중간만 바뀝니다. 이 부분을 먼저 걷어내면 DP 대상이 크게 줄어듭니다.

## 코드

```c
/*
 * ldiff.c - 줄 단위 LCS(Hirschberg, 선형 메모리) 기반 텍스트 비교기
 *
 * 빌드: gcc -O2 -o ldiff ldiff.c
 * 사용: ./ldiff old.txt new.txt > result.txt
 *
 * 출력 형식
 *   -내용   : old 에만 있는 줄(삭제)
 *   +내용   : new 에만 있는 줄(추가)
 *    내용   : 양쪽 공통 줄 (PRINT_COMMON 이 1일 때만 출력)
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

#define PRINT_COMMON 1   /* 0으로 바꾸면 -, + 줄만 출력 */

/* ---------- 공통 유틸 ---------- */

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "메모리 부족\n"); exit(1); }
    return p;
}

static void *xrealloc(void *p, size_t n)
{
    p = realloc(p, n ? n : 1);
    if (!p) { fprintf(stderr, "메모리 부족\n"); exit(1); }
    return p;
}

/* ---------- 파일 읽기 ---------- */

/* 파일을 줄 단위로 읽어 문자열 배열로 돌려준다. 줄 끝의 \n, \r 은 제거한다. */
static char **read_lines(const char *path, int *out_n)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(1); }

    size_t cap = 1024, n = 0;
    char **lines = xmalloc(cap * sizeof *lines);
    char *buf = NULL;
    size_t bcap = 0;
    ssize_t len;

    while ((len = getline(&buf, &bcap, fp)) != -1) {
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = '\0';
        if (n == cap) {
            cap *= 2;
            lines = xrealloc(lines, cap * sizeof *lines);
        }
        lines[n] = xmalloc((size_t)len + 1);
        memcpy(lines[n], buf, (size_t)len + 1);
        n++;
    }
    free(buf);
    fclose(fp);
    *out_n = (int)n;
    return lines;
}

/* ---------- 줄 → 정수 ID 변환(interning) ---------- */

static char    **g_str;   /* id -> 대표 문자열 */
static uint64_t *g_hash;  /* id -> 해시값 */
static int      *g_tab;   /* 해시 슬롯 -> id (-1 은 빈 칸) */
static size_t    g_cap;   /* 슬롯 수 (2의 거듭제곱) */
static int       g_nid;   /* 지금까지 부여한 id 개수 */

static uint64_t fnv1a(const char *s)
{
    uint64_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211ULL;
    }
    return h;
}

static void intern_init(size_t total_lines)
{
    g_cap = 16;
    while (g_cap < total_lines * 2) g_cap <<= 1;   /* 적재율 50% 이하 */
    g_tab = xmalloc(g_cap * sizeof *g_tab);
    for (size_t i = 0; i < g_cap; i++) g_tab[i] = -1;
    g_str  = xmalloc((total_lines + 1) * sizeof *g_str);
    g_hash = xmalloc((total_lines + 1) * sizeof *g_hash);
    g_nid = 0;
}

static int intern(char *s)
{
    uint64_t h = fnv1a(s);
    size_t i = (size_t)h & (g_cap - 1);
    while (g_tab[i] != -1) {
        int id = g_tab[i];
        /* 해시가 같아도 실제 문자열까지 비교해 충돌을 막는다 */
        if (g_hash[id] == h && strcmp(g_str[id], s) == 0)
            return id;
        i = (i + 1) & (g_cap - 1);
    }
    g_tab[i] = g_nid;
    g_str[g_nid] = s;
    g_hash[g_nid] = h;
    return g_nid++;
}

/* ---------- 출력 ---------- */

static char **TA, **TB;   /* 원본 줄 텍스트 */
static int   *A,  *B;     /* 줄 ID 배열 */
static int   *L1, *L2;    /* Hirschberg 용 DP 행 두 개 (길이 m+1) */

static void emit(char tag, const char *s)
{
#if !PRINT_COMMON
    if (tag == ' ') return;
#endif
    putchar(tag);
    fputs(s, stdout);
    putchar('\n');
}

/* ---------- LCS 길이 한 행 계산 ---------- */

/* row[j] = LCS(a[0..na), b[0..j))  (j = 0..nb) */
static void lcs_forward(const int *a, int na, const int *b, int nb, int *row)
{
    for (int j = 0; j <= nb; j++) row[j] = 0;
    for (int i = 0; i < na; i++) {
        int diag = 0;                 /* 이전 행의 row[j-1] */
        int ai = a[i];
        for (int j = 1; j <= nb; j++) {
            int up = row[j];          /* 이전 행의 row[j] */
            if (ai == b[j - 1])
                row[j] = diag + 1;
            else if (row[j - 1] > up)
                row[j] = row[j - 1];
            /* else row[j] = up (그대로) */
            diag = up;
        }
    }
}

/* row[j] = LCS(a[0..na), b[j..nb))  (j = 0..nb), 뒤에서부터 계산 */
static void lcs_backward(const int *a, int na, const int *b, int nb, int *row)
{
    for (int j = 0; j <= nb; j++) row[j] = 0;
    for (int i = na - 1; i >= 0; i--) {
        int diag = 0;                 /* 이전 행의 row[j+1] */
        int ai = a[i];
        for (int j = nb - 1; j >= 0; j--) {
            int down = row[j];
            if (ai == b[j])
                row[j] = diag + 1;
            else if (row[j + 1] > down)
                row[j] = row[j + 1];
            diag = down;
        }
    }
}

/* ---------- Hirschberg 재귀 ---------- */

/* A[a0..a1) 과 B[b0..b1) 의 차이를 순서대로 출력 */
static void hirschberg(int a0, int a1, int b0, int b1)
{
    int na = a1 - a0, nb = b1 - b0;

    if (na == 0) {
        for (int j = b0; j < b1; j++) emit('+', TB[j]);
        return;
    }
    if (nb == 0) {
        for (int i = a0; i < a1; i++) emit('-', TA[i]);
        return;
    }
    if (na == 1) {
        /* A 쪽 한 줄이 B 안에 있는지 찾는다 */
        int k = -1;
        for (int j = b0; j < b1; j++)
            if (B[j] == A[a0]) { k = j; break; }
        if (k < 0) {
            emit('-', TA[a0]);
            for (int j = b0; j < b1; j++) emit('+', TB[j]);
        } else {
            for (int j = b0; j < k; j++) emit('+', TB[j]);
            emit(' ', TA[a0]);
            for (int j = k + 1; j < b1; j++) emit('+', TB[j]);
        }
        return;
    }

    int mid = a0 + na / 2;

    lcs_forward (A + a0,  mid - a0, B + b0, nb, L1);
    lcs_backward(A + mid, a1 - mid, B + b0, nb, L2);

    /* L1[j] + L2[j] 가 최대인 분할 위치 찾기 */
    int best = -1, k = 0;
    for (int j = 0; j <= nb; j++) {
        int v = L1[j] + L2[j];
        if (v > best) { best = v; k = j; }
    }

    /* L1, L2 는 여기서 다 썼으므로 재귀에서 재사용해도 안전하다 */
    hirschberg(a0,  mid, b0,     b0 + k);
    hirschberg(mid, a1,  b0 + k, b1);
}

/* ---------- main ---------- */

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "사용법: %s <old_file> <new_file>\n", argv[0]);
        return 1;
    }

    /* 출력이 많을 수 있으니 버퍼를 크게 잡는다 */
    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);

    int n, m;
    TA = read_lines(argv[1], &n);
    TB = read_lines(argv[2], &m);

    /* 줄을 정수 ID로 변환 */
    intern_init((size_t)n + (size_t)m);
    A = xmalloc(((size_t)n + 1) * sizeof *A);
    B = xmalloc(((size_t)m + 1) * sizeof *B);
    for (int i = 0; i < n; i++) A[i] = intern(TA[i]);
    for (int j = 0; j < m; j++) B[j] = intern(TB[j]);

    /* 해시 테이블은 더 이상 필요 없으니 바로 해제 */
    free(g_tab);
    free(g_hash);
    free(g_str);

    /* 공통 앞부분 */
    int pre = 0;
    while (pre < n && pre < m && A[pre] == B[pre]) {
        emit(' ', TA[pre]);
        pre++;
    }

    /* 공통 뒷부분 (출력은 나중에) */
    int suf = 0;
    while (suf < n - pre && suf < m - pre &&
           A[n - 1 - suf] == B[m - 1 - suf])
        suf++;

    /* 가운데만 Hirschberg 로 비교 */
    int mb = m - pre - suf;
    L1 = xmalloc(((size_t)mb + 2) * sizeof *L1);
    L2 = xmalloc(((size_t)mb + 2) * sizeof *L2);
    hirschberg(pre, n - suf, pre, m - suf);

    /* 공통 뒷부분 출력 */
    for (int i = n - suf; i < n; i++) emit(' ', TA[i]);

    fflush(stdout);

    /* 정리 */
    for (int i = 0; i < n; i++) free(TA[i]);
    for (int j = 0; j < m; j++) free(TB[j]);
    free(TA); free(TB);
    free(A);  free(B);
    free(L1); free(L2);
    return 0;
}
```

## 사용 예

```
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
 apple
-banana
+blueberry
 cherry
 date
+elderberry
```

공통 줄 없이 바뀐 줄만 보고 싶으면 코드 위쪽의 `PRINT_COMMON`을 `0`으로 바꾸면 됩니다.

## 메모리 사용량 어림 (10만 줄 x 2)

| 항목 | 크기 |
|---|---|
| 줄 ID 배열 A, B | 4B x 20만 ≈ 0.8MB |
| DP 행 L1, L2 | 4B x 10만 x 2 ≈ 0.8MB |
| 해시 테이블(변환 후 해제) | 슬롯 2^19 x 4B + 해시값 8B x 20만 ≈ 3.7MB |
| 줄 포인터 배열 | 8B x 20만 ≈ 1.6MB |
| 줄 텍스트 원본 | 두 파일 크기 합 + malloc 오버헤드(줄당 약 16~32B) |

한 줄 평균 100바이트라고 하면 파일 하나가 약 10MB이므로, 전체를 다 합쳐도 대략 30MB 안팎입니다. 100MB 조건 안에 충분히 들어옵니다. 다만 줄 텍스트 자체는 결과 출력을 위해 메모리에 들고 있으므로, 두 파일 합이 70~80MB를 넘어가는 경우에는 텍스트 대신 각 줄의 파일 오프셋만 저장해 두고 출력할 때 `fseek`로 다시 읽는 방식으로 바꾸면 됩니다.

## 시간에 대해 솔직하게

Hirschberg는 메모리를 아끼는 대신 시간은 그대로 O(n·m)입니다. 앞뒤 공통부분을 걷어낸 뒤에도 가운데가 10만 x 10만으로 남는 최악의 경우(두 파일이 거의 전부 다른 경우)라면 DP 칸 계산이 약 2 x 100억 번 일어나므로, `-O2` 기준으로 수십 초 정도 걸릴 수 있습니다. 정확성이나 메모리 조건에는 문제가 없지만 속도가 중요하다면 다음을 고려해 보세요.

- **Myers 차이 알고리즘(O((n+m)·D), D는 바뀐 줄 수)**: `git diff`나 GNU `diff`가 쓰는 방식입니다. 바뀐 줄이 적을수록 압도적으로 빠르고, "middle snake" 기법을 쓰면 이것도 선형 메모리로 구현할 수 있습니다. 결과는 LCS와 같은 길이의 최소 편집 스크립트를 줍니다.
- 실제로 쓰는 파일이 "대부분 같고 일부만 바뀐" 경우라면, 위 코드의 앞뒤 잘라내기만으로도 체감 속도가 크게 좋아집니다.

정리하면, "10만 줄 + 100MB + 변경 내역 전체 출력"이라는 세 조건을 동시에 만족시키는 열쇠는 **LCS 표 전체를 만들지 않고 Hirschberg로 분할 정복하는 것**이고, 위 코드가 그 구현입니다.
