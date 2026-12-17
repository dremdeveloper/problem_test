/*
 * 문제 02 본 문제: 세 값의 중앙값 퀵 정렬(원고 A_1_3)의 비교 횟수를 1억 회 이상으로 만들기
 *
 * 이 프로그램이 확인하는 것
 *  1. 무작위 입력의 평균 비교 횟수(원고: 33만 회 정도)
 *  2. 널리 알려진 머서(Musser)의 킬러 수열(원고: 2,500만 회 남짓)
 *  3. 맥길로이(McIlroy)의 적대적 비교 함수로 만든 킬러 입력(조건: 1억 회 이상)
 *     그리고 그 입력을 실제 순열로 바꿔 다시 넣었을 때도 같은 횟수인지
 *  4. 같은 공격을 이 환경의 C 표준 라이브러리 qsort( )에 했을 때
 *  5. 방어책: 재귀 깊이가 2 * log2(N)을 넘으면 힙 정렬로 바꾸는 인트로 정렬에 같은 공격을 했을 때
 *
 * 비교 횟수는 원소끼리 비교한 횟수이며, 중앙값을 고르는 비교 3번도 셉니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 20000

static long long comparisons;

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* ---------- 1~3: 값을 직접 비교하는 원고 코드(횟수만 셈) ---------- */

static int less_value(int a, int b) { comparisons++; return a < b; }

static int partition_value(int A[], int left, int right) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j <= right - 1; j++) {
        if (less_value(A[j], pivot)) { i++; swap(&A[i], &A[j]); }
    }
    swap(&A[i + 1], &A[right]);
    return i + 1;
}

static void quickSortMed3(int A[], int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    if (less_value(A[mid], A[left])) swap(&A[mid], &A[left]);
    if (less_value(A[right], A[left])) swap(&A[right], &A[left]);
    if (less_value(A[right], A[mid])) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
    int p = partition_value(A, left, right);
    quickSortMed3(A, left, p - 1);
    quickSortMed3(A, p + 1, right);
}

/* ---------- 3~5: 맥길로이의 적대적 비교 함수 ----------
 * 배열에는 원소 번호(0..N-1)를 넣고, 원소의 값은 value[]에 따로 둡니다.
 * 처음에는 모든 원소가 '미정'(GAS)입니다. GAS는 어떤 확정값보다도 큽니다.
 * 미정인 원소 둘을 비교하면 그중 하나에 '지금까지 정한 값 다음으로 큰 값'(frozen)을 붙입니다.
 * 이때 직전 비교에서도 미정이었던 원소(피벗 후보, candidate)를 먼저 확정합니다.
 * 피벗은 남은 미정 원소보다 작은 값을 받으므로 분할마다 피벗 하나만 떨어져 나갑니다.
 */
static int* value;
static int GAS;
static int frozen;     /* 다음에 붙일 확정값 */
static int candidate;  /* 피벗 후보 */

static int adversary_compare(int x, int y) {
    comparisons++;
    if (value[x] == GAS && value[y] == GAS) {
        if (x == candidate) value[x] = frozen++;
        else value[y] = frozen++;
    }
    if (value[x] == GAS) candidate = x;
    else if (value[y] == GAS) candidate = y;
    return value[x] - value[y];
}

static void start_adversary(int A[]) {
    GAS = N - 1;
    frozen = 0;
    candidate = 0;
    for (int i = 0; i < N; i++) { value[i] = GAS; A[i] = i; }
}

static int partition_adv(int A[], int left, int right) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j <= right - 1; j++) {
        if (adversary_compare(A[j], pivot) < 0) { i++; swap(&A[i], &A[j]); }
    }
    swap(&A[i + 1], &A[right]);
    return i + 1;
}

static void quickSortMed3_adv(int A[], int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    if (adversary_compare(A[mid], A[left]) < 0) swap(&A[mid], &A[left]);
    if (adversary_compare(A[right], A[left]) < 0) swap(&A[right], &A[left]);
    if (adversary_compare(A[right], A[mid]) < 0) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
    int p = partition_adv(A, left, right);
    quickSortMed3_adv(A, left, p - 1);
    quickSortMed3_adv(A, p + 1, right);
}

/* qsort( )용 비교 함수 */
static int qsort_adv(const void* a, const void* b) {
    return adversary_compare(*(const int*)a, *(const int*)b);
}
static int qsort_value(const void* a, const void* b) {
    comparisons++;
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

/* ---------- 5: 방어책(인트로 정렬) ---------- */
static void sift_down(int A[], int i, int n) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, g = i;
        if (l < n && adversary_compare(A[l], A[g]) > 0) g = l;
        if (r < n && adversary_compare(A[r], A[g]) > 0) g = r;
        if (g == i) return;
        swap(&A[i], &A[g]);
        i = g;
    }
}
static void heap_sort(int A[], int n) {
    for (int i = n / 2 - 1; i >= 0; i--) sift_down(A, i, n);
    for (int end = n - 1; end > 0; end--) { swap(&A[0], &A[end]); sift_down(A, 0, end); }
}
static void introSort_adv(int A[], int left, int right, int depth_left) {
    if (left >= right) return;
    if (depth_left == 0) { heap_sort(A + left, right - left + 1); return; }
    int mid = left + (right - left) / 2;
    if (adversary_compare(A[mid], A[left]) < 0) swap(&A[mid], &A[left]);
    if (adversary_compare(A[right], A[left]) < 0) swap(&A[right], &A[left]);
    if (adversary_compare(A[right], A[mid]) < 0) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
    int p = partition_adv(A, left, right);
    introSort_adv(A, left, p - 1, depth_left - 1);
    introSort_adv(A, p + 1, right, depth_left - 1);
}

/* ---------- 보조 ---------- */
static unsigned long long rng_state = 12345;
static unsigned next_random(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return (unsigned)(rng_state >> 11);
}
static void shuffle(int* a, int n) {
    for (int i = n - 1; i > 0; i--) { int j = next_random() % (i + 1); swap(&a[i], &a[j]); }
}
static int is_permutation_1_to_n(const int* a) {
    char* seen = calloc(N + 1, 1);
    int ok = 1;
    for (int i = 0; i < N; i++) {
        if (a[i] < 1 || a[i] > N || seen[a[i]]) ok = 0; else seen[a[i]] = 1;
    }
    free(seen);
    return ok;
}
static int is_sorted(const int* a) {
    for (int i = 1; i < N; i++) if (a[i - 1] > a[i]) return 0;
    return 1;
}

int main(void) {
    int* A = malloc(sizeof(int) * N);
    int* B = malloc(sizeof(int) * N);
    value = malloc(sizeof(int) * N);
    const int RUNS = 20;

    /* 1. 무작위 입력 */
    double sum = 0;
    for (int t = 0; t < RUNS; t++) {
        for (int i = 0; i < N; i++) A[i] = i + 1;
        shuffle(A, N);
        comparisons = 0;
        quickSortMed3(A, 0, N - 1);
        sum += comparisons;
    }
    double random_avg = sum / RUNS;
    printf("1. 무작위 입력 %d번 평균: %.0f회\n", RUNS, random_avg);

    /* 2. 머서의 킬러 수열: 앞 절반은 1, k+2, 3, k+4, ... 뒤 절반은 2, 4, 6, ... */
    int k = N / 2;
    for (int i = 1; i <= k; i++) A[i - 1] = (i % 2) ? i : k + i - 1;
    for (int i = k + 1; i <= N; i++) A[i - 1] = 2 * (i - k);
    printf("2. 머서 수열이 1~%d의 순열인가: %s\n", N, is_permutation_1_to_n(A) ? "예" : "아니요");
    comparisons = 0;
    quickSortMed3(A, 0, N - 1);
    printf("   비교 %lld회 (N^2/16 = %lld), 정렬 결과 %s\n",
           comparisons, (long long)N * N / 16, is_sorted(A) ? "정상" : "오류");

    /* 3. 맥길로이의 적대적 비교 함수 */
    start_adversary(A);
    comparisons = 0;
    quickSortMed3_adv(A, 0, N - 1);
    long long attack = comparisons;
    for (int i = 0; i < N; i++) if (value[i] == GAS) value[i] = frozen++;
    for (int i = 0; i < N; i++) B[i] = value[i] + 1;   /* 원소 i의 확정값 = 입력 위치 i의 수 */
    printf("3. 적대적 비교 함수로 공격: %lld회 (N^2/4 = %lld)\n", attack, (long long)N * N / 4);
    printf("   확정값으로 만든 입력이 1~%d의 순열인가: %s\n", N, is_permutation_1_to_n(B) ? "예" : "아니요");
    comparisons = 0;
    quickSortMed3(B, 0, N - 1);
    printf("   그 입력을 원래 함수에 다시 넣으면: %lld회, 정렬 결과 %s\n",
           comparisons, is_sorted(B) ? "정상" : "오류");

    /* 4. 이 환경의 qsort( ) */
    start_adversary(A);
    comparisons = 0;
    qsort(A, N, sizeof(int), qsort_adv);
    long long qsort_attack = comparisons;
    sum = 0;
    for (int t = 0; t < RUNS; t++) {
        for (int i = 0; i < N; i++) A[i] = i + 1;
        shuffle(A, N);
        comparisons = 0;
        qsort(A, N, sizeof(int), qsort_value);
        sum += comparisons;
    }
    printf("4. qsort( ) 공격: %lld회, 무작위 평균 %.0f회, %.2f배\n",
           qsort_attack, sum / RUNS, qsort_attack / (sum / RUNS));

    /* 5. 방어책 */
    int lg = 0;
    while ((1 << (lg + 1)) <= N) lg++;
    start_adversary(A);
    comparisons = 0;
    introSort_adv(A, 0, N - 1, 2 * lg);
    printf("5. 인트로 정렬(깊이 한도 %d) 공격: %lld회, 무작위 입력의 %.1f배\n",
           2 * lg, comparisons, comparisons / random_avg);

    free(A); free(B); free(value);
    return 0;
}
