## 원래 코드가 느려지는 이유

원래 코드는 입력에 따라 두 군데에서 무너집니다.

1. **같은 값이 많을 때 (입력 4, 5)**
   `partition`은 `cmp(A[j], pivot) < 0`, 즉 "피벗보다 작은 것"만 왼쪽으로 보냅니다. 모든 값이 같으면 왼쪽으로 가는 원소가 하나도 없어서 매번 `p = left`가 되고, 오른쪽 구간 크기가 n-1, n-2, …로 한 칸씩만 줄어듭니다. 비교 횟수는 약 N²/2(N = 20,000이면 약 2억 회)이고, 재귀 깊이도 N까지 내려가서 스택이 넘칠 수도 있습니다.
2. **피벗 후보 세 개를 노린 입력 (입력 6, 7)**
   세 값의 중앙값은 항상 "첫째, 가운데, 마지막" 세 자리만 보기 때문에, 머서의 킬러 수열이나 맥길로이의 적대적 비교 함수처럼 그 세 자리에 일부러 작은 값을 몰아 주면 매번 한쪽 구간이 1~2개로만 잘립니다. 역시 N²에 가까워집니다.

## 고친 내용

인트로 정렬의 뼈대(퀵 정렬 + 깊이 제한 + 힙 정렬 + 작은 구간은 삽입 정렬)에 더해, 비교 횟수 상한 4 × N log₂N을 넉넉하게 지키려고 세 가지를 같이 바꿨습니다.

| 바꾼 것 | 이유 |
|---|---|
| 재귀 깊이가 2 × ⌊log₂n⌋(N = 20,000이면 28)을 넘으면 그 구간을 힙 정렬 | 어떤 입력이 와도 O(N log N)을 보장하는 인트로 정렬의 핵심입니다. |
| 분할을 로무토(Lomuto) 방식에서 호어(Hoare) 방식으로 변경. 양쪽 포인터가 피벗과 **같은 값에서도 멈추고** 교환 | 모든 값이 같은 배열에서도 구간이 반반으로 나뉩니다. 로무토 방식 그대로 두면 이런 입력에서 깊이 제한 28단계를 매번 "원소 하나 떼어내기"로 낭비하고 결국 힙 정렬로 넘어갑니다. |
| 힙 정렬은 상향식(bottom-up, Floyd 방식) sift-down 사용 | 보통 힙 정렬은 한 층 내려갈 때마다 비교를 2번(두 자식끼리, 큰 자식과 내려오는 값) 해서 약 2N log₂N 회를 씁니다. 상향식은 먼저 큰 자식만 따라 잎까지 내려간 뒤(층당 1번) 거꾸로 몇 칸만 올라오므로 약 N log₂N 회로 줄어듭니다. 적대적 입력에서는 "28단계 분할 + 힙 정렬"을 다 치르기 때문에 이 차이가 중요합니다. |
| 원소 16개 이하 구간은 삽입 정렬 | 작은 구간에서는 퀵 정렬의 세 값 중앙값 고르기와 재귀 비용이 아깝습니다. |
| 작은 쪽 구간만 재귀하고 큰 쪽은 반복문으로 처리 | 스택 깊이가 log₂N 이하로 묶입니다. |

원소끼리의 비교는 분할, 힙 정렬, 삽입 정렬 모두 `cmp`로만 합니다. 배열 원소를 `<`, `>`로 직접 비교하는 곳은 없습니다.

## 코드

정렬 함수와, 일곱 가지 입력으로 비교 횟수와 정렬 결과를 확인하는 테스트 코드를 한 파일에 넣었습니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ===================== 인트로 정렬 ===================== */

#define INSERTION_CUTOFF 16

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* A[lo..hi] 삽입 정렬 */
static void insertionSort(int A[], int lo, int hi, int (*cmp)(int, int)) {
    for (int i = lo + 1; i <= hi; i++) {
        int x = A[i];
        int j = i - 1;
        while (j >= lo && cmp(x, A[j]) < 0) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = x;
    }
}

/* 상향식 sift-down: H[0..m-1]이 최대 힙일 때 root 자리의 값을 제자리로 내린다.
   1단계: 큰 자식만 따라 잎까지 구멍(hole)을 내린다(층마다 비교 1번).
   2단계: 원래 root 값 x가 들어갈 자리까지 구멍을 거꾸로 올린다. */
static void siftDown(int H[], int root, int m, int (*cmp)(int, int)) {
    int x = H[root];
    int hole = root;
    int child;

    while ((child = 2 * hole + 2) < m) {          /* 자식이 둘 다 있는 동안 */
        if (cmp(H[child], H[child - 1]) < 0) child--;   /* 큰 자식 고르기 */
        H[hole] = H[child];
        hole = child;
    }
    if (child == m) {                              /* 왼쪽 자식만 있는 경우 */
        H[hole] = H[child - 1];
        hole = child - 1;
    }

    while (hole > root) {
        int parent = (hole - 1) / 2;
        if (cmp(H[parent], x) >= 0) break;         /* 부모 >= x 이면 여기가 x 자리 */
        H[hole] = H[parent];
        hole = parent;
    }
    H[hole] = x;
}

/* A[lo..hi] 힙 정렬 */
static void heapSortRange(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* H = A + lo;
    int m = hi - lo + 1;
    for (int r = m / 2 - 1; r >= 0; r--)
        siftDown(H, r, m, cmp);
    for (int end = m - 1; end > 0; end--) {
        swap(&H[0], &H[end]);
        siftDown(H, 0, end, cmp);
    }
}

/* 세 값의 중앙값 + 호어 분할.
   반환값 p에 대해 A[lo..p-1] <= A[p] <= A[p+1..hi] 가 된다.
   피벗과 같은 값에서도 양쪽 포인터가 멈추므로, 같은 값이 많아도 반반으로 나뉜다. */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi],  A[lo]) < 0) swap(&A[hi],  &A[lo]);
    if (cmp(A[hi],  A[mid]) < 0) swap(&A[hi], &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi]. 중앙값을 맨 앞으로 옮겨 피벗으로 쓴다.
       A[hi](최댓값)는 i 쪽 보초 역할을 해서 i가 배열 밖으로 나가지 않는다. */
    swap(&A[lo], &A[mid]);
    int pivot = A[lo];

    int i = lo, j = hi + 1;
    for (;;) {
        do { i++; } while (cmp(A[i], pivot) < 0);
        do { j--; } while (cmp(pivot, A[j]) < 0);
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[lo], &A[j]);
    return j;
}

static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > INSERTION_CUTOFF) {
        if (depth == 0) {                 /* 너무 깊어졌으면 이 구간은 힙 정렬 */
            heapSortRange(A, lo, hi, cmp);
            return;
        }
        depth--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽만 재귀, 큰 쪽은 반복 → 스택 깊이 O(log N) */
        if (p - lo < hi - p) {
            introLoop(A, lo, p - 1, depth, cmp);
            lo = p + 1;
        } else {
            introLoop(A, p + 1, hi, depth, cmp);
            hi = p - 1;
        }
    }
    insertionSort(A, lo, hi, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (A == NULL || n < 2) return;
    int lg = 0;
    for (int k = n; k > 1; k >>= 1) lg++;   /* lg = floor(log2 n) */
    introLoop(A, 0, n - 1, 2 * lg, cmp);
}

/* ===================== 테스트 코드 ===================== */

static long long g_count;

static int cmp_int(int a, int b) {
    g_count++;
    return (a > b) - (a < b);
}

/* 맥길로이 적대적 비교 함수 (문제에 주어진 그대로) */
static int *val, gas, nsolid, candidate;
static int cmp_adv(int x, int y) {
    if (val[x] == gas && val[y] == gas) {
        if (x == candidate) val[x] = nsolid++;
        else val[y] = nsolid++;
    }
    if (val[x] == gas) candidate = x;
    else if (val[y] == gas) candidate = y;
    return (val[x] > val[y]) - (val[x] < val[y]);
}
static int cmp_adv_counted(int x, int y) {
    g_count++;
    return cmp_adv(x, y);
}

/* 재현 가능한 난수 (xorshift32) */
static unsigned int rng_state = 2463534242u;
static unsigned int xorshift32(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill_random(int A[], int n) {
    for (int i = 0; i < n; i++) A[i] = i + 1;
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(xorshift32() % (unsigned int)(i + 1));
        swap(&A[i], &A[j]);
    }
}
static void fill_sorted(int A[], int n)   { for (int i = 0; i < n; i++) A[i] = i + 1; }
static void fill_reversed(int A[], int n) { for (int i = 0; i < n; i++) A[i] = n - i; }
static void fill_equal(int A[], int n)    { for (int i = 0; i < n; i++) A[i] = 1; }

/* 1, 2, ..., N/2, N/2, ..., 1  (n은 짝수) */
static void fill_organ(int A[], int n) {
    for (int i = 0; i < n / 2; i++) A[i] = i + 1;
    for (int i = n / 2; i < n; i++) A[i] = n - i;
}

/* 머서(Musser)의 세 값 중앙값 킬러 수열, n = 2k (k는 짝수, 즉 n은 4의 배수)
   예: n = 8 → 1 5 3 7 2 4 6 8 */
static void fill_musser_killer(int A[], int n) {
    int k = n / 2;
    for (int i = 1; i <= k; i++) {
        if (i % 2 == 1) {
            A[i - 1] = i;
            A[i]     = k + i;
        }
        A[k + i - 1] = 2 * i;
    }
}

static int qsort_int(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static int run_value_case(const char* name, void (*fill)(int[], int), int n, double limit) {
    int* A = malloc(sizeof(int) * n);
    int* B = malloc(sizeof(int) * n);
    fill(A, n);
    memcpy(B, A, sizeof(int) * n);
    qsort(B, n, sizeof(int), qsort_int);       /* 정답 (비교 횟수에 안 셈) */

    g_count = 0;
    introSort(A, n, cmp_int);

    int sorted_ok = memcmp(A, B, sizeof(int) * n) == 0;
    int count_ok = g_count <= limit;
    printf("%-26s cmp = %9lld  %-6s %s\n", name, g_count,
           count_ok ? "OK" : "OVER", sorted_ok ? "sorted" : "WRONG");
    free(A); free(B);
    return sorted_ok && count_ok;
}

static int run_adversary_case(int n, double limit) {
    int* A = malloc(sizeof(int) * n);
    int* seen = calloc(n, sizeof(int));
    val = malloc(sizeof(int) * n);
    gas = n; nsolid = 0; candidate = 0;
    for (int i = 0; i < n; i++) { val[i] = gas; A[i] = i; }

    g_count = 0;
    introSort(A, n, cmp_adv_counted);

    int sorted_ok = 1;
    for (int i = 0; i < n; i++) {               /* 원소 번호가 0..n-1 순열인지 */
        if (A[i] < 0 || A[i] >= n || seen[A[i]]++) { sorted_ok = 0; break; }
    }
    for (int i = 1; sorted_ok && i < n; i++) {  /* 정해진 값 기준으로 정렬됐는지 */
        if (val[A[i - 1]] > val[A[i]]) sorted_ok = 0;
    }
    int count_ok = g_count <= limit;
    printf("%-26s cmp = %9lld  %-6s %s\n", "7. McIlroy adversary", g_count,
           count_ok ? "OK" : "OVER", sorted_ok ? "sorted" : "WRONG");
    free(A); free(seen); free(val);
    return sorted_ok && count_ok;
}

int main(void) {
    const int n = 20000;
    const double limit = 4.0 * n * log2((double)n);
    printf("N = %d, limit = 4 N log2 N = %.0f\n\n", n, limit);

    int ok = 1;
    ok &= run_value_case("1. random permutation", fill_random,        n, limit);
    ok &= run_value_case("2. sorted",             fill_sorted,        n, limit);
    ok &= run_value_case("3. reversed",           fill_reversed,      n, limit);
    ok &= run_value_case("4. all equal",          fill_equal,         n, limit);
    ok &= run_value_case("5. organ pipe",         fill_organ,         n, limit);
    ok &= run_value_case("6. Musser killer",      fill_musser_killer, n, limit);
    ok &= run_adversary_case(n, limit);

    printf("\n%s\n", ok ? "ALL PASSED" : "SOME FAILED");
    return ok ? 0 : 1;
}
```

컴파일과 실행은 이렇게 하면 됩니다(`log2` 때문에 `-lm`이 필요합니다).

```
gcc -O2 -Wall -std=c11 introsort.c -o introsort -lm
./introsort
```

## 왜 상한(약 114만 회) 안에 들어가는지

N = 20,000이면 log₂N ≈ 14.29이고, 상한은 4 × 20,000 × 14.29 ≈ 1,143,000회입니다.

가장 불리한 경우는 적대적 비교 함수(입력 7)나 킬러 수열(입력 6)처럼 분할이 계속 한쪽으로 쏠려서 깊이 제한까지 다 쓰고 힙 정렬로 넘어가는 경우입니다. 이때 비용을 나눠 보면 다음과 같습니다.

- **분할 28단계**: 호어 분할은 구간 크기 n에 대해 비교를 대략 n + 2번, 세 값 중앙값에 3번을 씁니다. 쏠린 분할에서는 한 단계에 원소가 몇 개씩만 빠지므로 많아야 28 × 20,000 ≈ 56만 회입니다.
- **남은 구간의 힙 정렬**: 상향식 힙 정렬은 힙 만들기 약 2N, 정렬 단계 약 N log₂N(층마다 비교 1번으로 내려가고, 올라오는 비교는 보통 한두 번)이라 대략 30만~35만 회입니다. 보통 힙 정렬(약 2N log₂N ≈ 57만 회)을 썼다면 56만 + 57만 ≈ 113만 회로 상한에 거의 닿아서 아슬아슬했을 텐데, 상향식으로 바꾼 덕분에 여유가 생깁니다.

합치면 최악이 대략 90만 회 안팎이라 상한보다 20% 이상 낮습니다.

나머지 입력은 깊이 제한에 걸릴 일이 거의 없습니다.

- 무작위, 정렬, 역순, 올라갔다 내려가는 배열은 세 값의 중앙값이 거의 가운데 값을 골라 주므로 대략 N log₂N 정도(30만 회 전후)에서 끝납니다.
- 모든 값이 같은 배열은 호어 분할이 같은 값에서도 멈추고 교환하기 때문에 매번 반반으로 나뉘어, 이것도 N log₂N 수준입니다. 원래 코드처럼 2억 회까지 가지 않습니다.

위 숫자는 분석으로 잡은 어림값이니, 실제 횟수는 테스트 코드를 돌려서 표의 `cmp =` 값으로 확인해 보시면 됩니다. 일곱 줄 모두 `OK`와 `sorted`가 나오고 마지막에 `ALL PASSED`가 찍히면 요구 사항을 만족한 것입니다.

## 참고할 점

- 머서 킬러 수열은 원래 "첫째, 가운데, 마지막의 중앙값 + 특정 분할 방식"을 겨냥해 만든 수열이라, 분할 방식을 호어로 바꾼 이 코드에서는 원래만큼 치명적이지 않을 수 있습니다. 그래도 깊이 제한이 있으니 어느 쪽이든 상한 안에 들어갑니다.
- `fill_musser_killer`는 n이 4의 배수일 때만 순열이 됩니다. N = 20,000은 조건을 만족합니다.
- 맥길로이 적대적 비교 함수는 비교하는 순간에 값을 정하기 때문에, 정렬 결과는 배열 값이 아니라 `val[A[i]]`가 오름차순인지로 확인합니다. 테스트 코드도 그렇게 검사합니다.
- 인트로 정렬은 안정 정렬이 아닙니다. 같은 값의 원래 순서를 지켜야 한다면 병합 정렬 계열을 써야 합니다.
