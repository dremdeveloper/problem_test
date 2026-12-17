/*
 * 문제 02 확인 도구: 독자가 쓴 introSort( )를 일곱 가지 입력에 넣고
 * cmp를 부르는 횟수가 4 × N log₂N 이하인지, 정렬 결과가 맞는지 확인합니다.
 *
 * 독자의 파일에는 void introSort(int A[], int n, int (*cmp)(int, int))가 있어야 하고 main( )은 없어야 합니다.
 * 컴파일: gcc -O2 harness02.c 내_정렬.c -o check02 -lm
 * 일곱 입력에 앞서 빈 배열, 원소 한 개, 중복이 섞인 작은 배열 2,000개의 정렬 결과도 봅니다(비교 횟수는 세지 않음).
 * 실행:   ./check02          (N = 20,000)
 *         ./check02 100000   (N을 바꿔서)
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

void introSort(int A[], int n, int (*cmp)(int, int));

static long long count;
static int cmp_value(int a, int b) { count++; return (a > b) - (a < b); }

/* 맥길로이(McIlroy)의 적대적 비교 함수: 배열에는 원소 번호를 넣고, 값은 비교하는 순간에 정합니다.
 * 아직 값이 정해지지 않은 원소(gas)는 가장 큰 값처럼 대하다가, 둘 다 정해지지 않았을 때 하나를 굳힙니다. */
static int *val, gas, nsolid, candidate;
static int cmp_adv(int x, int y)
{
    count++;
    if (val[x] == gas && val[y] == gas) { if (x == candidate) val[x] = nsolid++; else val[y] = nsolid++; }
    if (val[x] == gas) candidate = x; else if (val[y] == gas) candidate = y;
    return (val[x] > val[y]) - (val[x] < val[y]);
}

static unsigned long long st = 12345;
static unsigned rnd(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return (unsigned)(st >> 11); }

static void make(int *A, int n, int kind)
{
    int k = n / 2;
    for (int i = 0; i < n; i++) A[i] = i + 1;                         /* 2. 정렬됨 */
    if (kind == 0) { st = 12345; for (int i = n - 1; i > 0; i--) { int j = rnd() % (i + 1); int t = A[i]; A[i] = A[j]; A[j] = t; } }
    else if (kind == 2) { for (int i = 0; i < n; i++) A[i] = n - i; }
    else if (kind == 3) { for (int i = 0; i < n; i++) A[i] = 7; }
    else if (kind == 4) { for (int i = 0; i < n; i++) A[i] = i < k ? i + 1 : n - i; }
    else if (kind == 5) {                                               /* 머서(Musser)의 킬러 수열 */
        for (int i = 1; i <= k; i++) A[i - 1] = (i % 2) ? i : k + i - 1;
        for (int i = k + 1; i <= n; i++) A[i - 1] = 2 * (i - k);
    }
}

static int cmp_int(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; return (x > y) - (x < y); }

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 20000;
    if (n < 2) { fprintf(stderr, "N은 2 이상이어야 합니다\n"); return 2; }
    double nlogn = n * log2(n), limit = 4 * nlogn;
    const char *name[7] = { "무작위", "정렬됨", "역순", "모두 같은 값", "올라갔다 내려감", "머서의 킬러 수열", "적대적 비교 함수" };
    int *A = malloc(n * sizeof *A), *B = malloc(n * sizeof *B), *E = malloc(n * sizeof *E);
    val = malloc(n * sizeof *val);
    char *seen = malloc(n);
    double worst = 0; int all_ok = 1;
    /* 작은 배열: 길이 0 ~ 39, 값의 종류를 1 ~ 50가지로 바꿔 가며 */
    int small_bad = 0;
    for (int t = 0; t < 2000; t++) {
        int len = t % 40, kinds = 1 + t / 40, a[41], b[41];
        for (int i = 0; i < len; i++) a[i] = b[i] = (int)(rnd() % (unsigned)kinds);
        a[len] = -777;                                 /* 배열 끝을 넘겨 쓰는지 */
        introSort(a, len, cmp_value);
        qsort(b, (size_t)len, sizeof *b, cmp_int);
        int bad = a[len] != -777;
        for (int i = 0; i < len; i++) if (a[i] != b[i]) bad = 1;
        small_bad += bad;
    }
    printf("작은 배열 2,000개(빈 배열, 원소 한 개, 중복 포함): 틀린 배열 %d개\n", small_bad);
    if (small_bad) all_ok = 0;
    printf("N = %d, 기준 4 × N log₂N = %.0f회\n", n, limit);
    for (int kind = 0; kind < 7; kind++) {
        int (*c)(int, int) = cmp_value;
        if (kind == 6) { c = cmp_adv; gas = n; nsolid = 0; candidate = 0; for (int i = 0; i < n; i++) { val[i] = gas; A[i] = i; } }
        else make(A, n, kind);
        for (int i = 0; i < n; i++) B[i] = A[i];
        count = 0;
        introSort(A, n, c);
        long long cnt = count;
        int sorted = 1;
        if (kind != 6) {
            for (int i = 0; i < n; i++) E[i] = B[i];
            qsort(E, n, sizeof *E, cmp_int);
            for (int i = 0; i < n; i++) if (E[i] != A[i]) sorted = 0;
        } else {
            /* 원소 번호가 하나씩 다 있고, 비교 함수가 정한 값의 순서대로 놓였는지 */
            for (int i = 0; i < n; i++) seen[i] = 0;
            for (int i = 0; i < n; i++) { if (A[i] < 0 || A[i] >= n || seen[A[i]]) sorted = 0; else seen[A[i]] = 1; }
            if (sorted) for (int i = 1; i < n; i++) if (cmp_adv(A[i - 1], A[i]) > 0) sorted = 0;
        }
        double ratio = cnt / nlogn;
        if (ratio > worst) worst = ratio;
        int ok = sorted && cnt <= limit;
        if (!ok) all_ok = 0;
        printf("%d. %s: 비교 %lld회 (N log₂N의 %.2f배) %s%s\n", kind + 1, name[kind], cnt, ratio,
               cnt <= limit ? "" : " 기준 초과", sorted ? "" : " 정렬 결과 틀림");
    }
    printf("가장 나쁜 입력: N log₂N의 %.2f배\n", worst);
    printf("결과: %s\n", all_ok ? "통과" : "실패");
    return all_ok ? 0 : 1;
}
