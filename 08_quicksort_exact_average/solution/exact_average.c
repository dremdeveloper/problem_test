/*
 * 문제 08: 09장 퀵 정렬의 평균 비교 횟수를 정확한 식으로
 *
 *  1. N = 1~8의 모든 순열을 09장 quickSort( )로 정렬해 비교 횟수의 평균을 분수로 구하고,
 *     식 2(N+1)H(N) - 4N과 비교합니다.
 *  2. 무작위 이진 탐색 트리의 평균 깊이(루트 깊이 0)를 모든 삽입 순서로 구해
 *     2(1 + 1/N)H(N) - 4와 비교합니다(N = 1~8).
 *  3. N = 100만에서 식으로 계산한 평균 / (N log2 N)과, 무작위 입력으로 세 번 잰 비율을 비교합니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef long long ll;

static ll gcd(ll a, ll b) { while (b) { ll t = a % b; a = b; b = t; } return a < 0 ? -a : a; }
typedef struct { ll num, den; } Frac;
static Frac frac(ll n, ll d) { ll g = gcd(n, d); return (Frac){n / g, d / g}; }
static Frac add(Frac a, Frac b) { return frac(a.num * b.den + b.num * a.den, a.den * b.den); }
static Frac mul_int(Frac a, ll k) { return frac(a.num * k, a.den); }

static ll comparisons;

/* 09장 partition( )과 quickSort( ), 비교 A[j] < pivot 한 번마다 셈 */
static int partition(int A[], int left, int right) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j <= right - 1; j++) {
        comparisons++;
        if (A[j] < pivot) { i++; int t = A[i]; A[i] = A[j]; A[j] = t; }
    }
    int t = A[i + 1]; A[i + 1] = A[right]; A[right] = t;
    return i + 1;
}
static void quickSort(int A[], int left, int right) {
    if (left >= right) return;
    int p = partition(A, left, right);
    quickSort(A, left, p - 1);
    quickSort(A, p + 1, right);
}

/* 이진 탐색 트리: 깊이 합 */
typedef struct Node { int key; struct Node *l, *r; } Node;
static Node pool[16];
static int pool_used;
static ll depth_sum;
static void bst_insert(Node** t, int key, int depth) {
    while (*t) { depth++; t = key < (*t)->key ? &(*t)->l : &(*t)->r; }
    *t = &pool[pool_used++];
    (*t)->key = key; (*t)->l = (*t)->r = NULL;
    depth_sum += depth;
}

static int perm[16], used[16];
static ll total_cmp, total_depth, perm_count;
static void enumerate(int d, int n) {
    if (d == n) {
        int A[16];
        for (int i = 0; i < n; i++) A[i] = perm[i];
        comparisons = 0;
        quickSort(A, 0, n - 1);
        total_cmp += comparisons;
        pool_used = 0; depth_sum = 0;
        Node* root = NULL;
        for (int i = 0; i < n; i++) bst_insert(&root, perm[i], 0);
        total_depth += depth_sum;
        perm_count++;
        return;
    }
    for (int v = 1; v <= n; v++) if (!used[v]) { used[v] = 1; perm[d] = v; enumerate(d + 1, n); used[v] = 0; }
}

static Frac harmonic(int n) { Frac h = {0, 1}; for (int i = 1; i <= n; i++) h = add(h, frac(1, i)); return h; }

static unsigned long long rng_state = 88172645463325252ULL;
static unsigned long long next_random(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return rng_state;
}

int main(void) {
    printf("N | 모든 순열의 평균 비교 | 식 2(N+1)H(N)-4N | 평균 깊이 | 식 2(1+1/N)H(N)-4\n");
    for (int n = 1; n <= 8; n++) {
        total_cmp = total_depth = perm_count = 0;
        enumerate(0, n);
        Frac avg = frac(total_cmp, perm_count);
        Frac h = harmonic(n);
        Frac formula = add(mul_int(h, 2 * (n + 1)), frac(-4LL * n, 1));
        Frac depth = frac(total_depth, perm_count * n);
        /* 2(1 + 1/N)H(N) - 4 = 2H(N) + 2H(N)/N - 4 */
        Frac depth_formula = add(add(mul_int(h, 2), frac(2 * h.num, h.den * n)), frac(-4, 1));
        printf("%d | %lld/%lld | %lld/%lld | %lld/%lld | %lld/%lld\n", n, avg.num, avg.den, formula.num, formula.den,
               depth.num, depth.den, depth_formula.num, depth_formula.den);
    }

    const int N = 1000000;
    double H = 0;
    for (int i = 1; i <= N; i++) H += 1.0 / i;
    double expected = 2.0 * (N + 1) * H - 4.0 * N;
    double nlog = N * log2((double)N);
    printf("N = 100만, 식으로 계산한 비율 %.4f, 근사 2N ln N / (N log2 N) = %.4f\n",
           expected / nlog, 2 * N * log((double)N) / nlog);
    int* A = malloc(sizeof(int) * N);
    for (int run = 1; run <= 3; run++) {
        for (int i = 0; i < N; i++) A[i] = i;
        for (int i = N - 1; i > 0; i--) { int j = (int)(next_random() % (i + 1)); int t = A[i]; A[i] = A[j]; A[j] = t; }
        comparisons = 0;
        quickSort(A, 0, N - 1);
        printf("  무작위 입력 %d번째 측정: 비율 %.4f\n", run, comparisons / nlog);
    }
    free(A);
    return 0;
}
