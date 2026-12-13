## 원래 코드가 느려지는 이유

느려지는 원인은 두 가지입니다.

1. **분할 방식(Lomuto)이 같은 값을 한쪽으로 몰아 버립니다.** `cmp(A[j], pivot) < 0`일 때만 왼쪽으로 보내므로 피벗과 같은 값은 모두 오른쪽에 남습니다. 모든 값이 같은 배열이면 매번 피벗이 맨 왼쪽에 자리 잡아 구간이 1씩만 줄고, 비교 횟수가 약 N²/2(N = 20,000이면 2억 회)가 됩니다.
2. **세 값의 중앙값도 나쁜 피벗을 고를 수 있습니다.** 머서의 킬러 수열, 맥길로이 적대적 비교 함수, 그리고 이 코드에서는 올라갔다 내려가는 배열까지도, 한 번 분할할 때마다 원소가 두어 개씩만 떨어져 나가게 만들 수 있습니다. 그러면 재귀 깊이가 N에 가까워지고 비교 횟수가 N²에 가까워집니다.

## 고친 내용

1. **재귀 깊이 제한(인트로 정렬의 핵심)**: 깊이 한도를 2⌊log₂N⌋로 둡니다(N = 20,000이면 28). 한도를 다 쓴 구간은 더 쪼개지 않고 힙 정렬로 정렬합니다. 그래서 퀵 정렬 부분이 아무리 나쁘게 흘러가도 각 원소는 분할에 최대 28번만 참여합니다.
2. **분할을 Hoare 방식(같은 값에서 멈추는 방식)으로 바꿨습니다.** 왼쪽 포인터는 피벗 이상인 값에서, 오른쪽 포인터는 피벗 이하인 값에서 멈추고 서로 바꿉니다. 모든 값이 같으면 두 포인터가 매번 멈추며 교환하다가 가운데에서 만나므로 구간이 정확히 반으로 갈립니다. 세 값의 중앙값 정렬로 `A[lo] ≤ 피벗`이 보장되므로 이 값이 보초(sentinel)가 되어 범위 검사도 필요 없습니다.
3. **힙 정렬은 bottom-up 방식에 이분 탐색을 더했습니다.** 보통 힙 정렬은 한 층 내려갈 때마다 비교를 2번 해서 약 2N log₂N 회를 씁니다. 퀵 정렬 부분에서 이미 28N 회 가까이 쓴 뒤라면 합계가 기준(약 114만 회)에 너무 가까워집니다. 그래서 다음처럼 바꿨습니다.
   - 내려갈 때는 두 자식 중 큰 쪽만 골라 잎까지 내려갑니다(한 층에 비교 1번).
   - 그 경로 위의 값들은 위에서 아래로 내림차순이므로, 내리려던 값이 들어갈 자리를 **이분 탐색**으로 찾습니다(N = 20,000이면 경로 길이가 15 이하라 비교 4번 이하).
   - 그래서 힙 정렬 비교 횟수가 최악에도 약 N log₂N + 6N 회로 묶입니다.
4. **원소가 16개 이하인 구간은 삽입 정렬로 처리합니다.** 이때 비교는 구간 하나에 최대 120회, 원소 하나로 치면 7.5회 이하입니다.

원소끼리의 비교는 퀵 정렬, 힙 정렬, 삽입 정렬 모두 `cmp`로만 합니다.

## 코드 (인트로 정렬 + 일곱 가지 입력 검사)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ===================== 인트로 정렬 ===================== */

#define INSERTION_CUTOFF 16

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* 작은 구간용 삽입 정렬: A[lo..hi] */
static void insertionSort(int A[], int lo, int hi, int (*cmp)(int, int)) {
    for (int i = lo + 1; i <= hi; i++) {
        int x = A[i];
        int j = i - 1;
        while (j >= lo && cmp(A[j], x) > 0) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = x;
    }
}

/*
 * B[0..m-1]을 최대 힙으로 보고, root 자리의 값을 알맞은 자리로 내린다.
 * 1단계: 큰 자식만 따라 잎까지 내려간다(한 층에 비교 1번).
 * 2단계: root에서 잎까지의 경로는 내림차순이므로, x가 들어갈 자리를 이분 탐색한다.
 * 3단계: 경로의 값들을 한 칸씩 위로 올리고 x를 그 자리에 넣는다.
 */
static void siftDown(int B[], int root, int m, int (*cmp)(int, int)) {
    int x = B[root];

    /* 1단계 */
    int leaf = root, h = 0;            /* h: root에서 leaf까지의 깊이 */
    for (;;) {
        int c = 2 * leaf + 1;
        if (c >= m) break;
        if (c + 1 < m && cmp(B[c + 1], B[c]) > 0) c++;
        leaf = c;
        h++;
    }

    /* 2단계: 경로에서 d번째(0 = root) 노드의 번호는 ((leaf + 1) >> (h - d)) - 1
       B[경로 d] >= x 를 만족하는 가장 깊은 d를 찾는다. d = 0이면 x는 root에 그대로 둔다. */
    int lo = 0, hi = h;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        int node = ((leaf + 1) >> (h - mid)) - 1;
        if (cmp(B[node], x) >= 0) lo = mid;
        else hi = mid - 1;
    }

    /* 3단계 */
    int prev = root;
    for (int d = 1; d <= lo; d++) {
        int node = ((leaf + 1) >> (h - d)) - 1;
        B[prev] = B[node];
        prev = node;
    }
    B[prev] = x;
}

/* A[lo..hi]를 힙 정렬 */
static void heapSort(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* B = A + lo;
    int m = hi - lo + 1;
    for (int i = m / 2 - 1; i >= 0; i--) siftDown(B, i, m, cmp);
    for (int end = m - 1; end > 0; end--) {
        swap(&B[0], &B[end]);
        siftDown(B, 0, end, cmp);
    }
}

/* 세 값의 중앙값 + Hoare 방식 분할. 구간 크기는 3 이상이어야 한다. 피벗의 최종 위치를 돌려준다. */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi], A[lo]) < 0)  swap(&A[hi], &A[lo]);
    if (cmp(A[hi], A[mid]) < 0) swap(&A[hi], &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi] */

    swap(&A[mid], &A[hi - 1]);         /* 피벗을 hi-1에 둔다 */
    int pivot = A[hi - 1];

    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) { }   /* A[hi-1] == pivot 에서 반드시 멈춤 */
        while (cmp(pivot, A[--j]) < 0) { }   /* A[lo] <= pivot 에서 반드시 멈춤 */
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);           /* 피벗을 제자리로 */
    return i;
}

static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > INSERTION_CUTOFF) {
        if (depth == 0) {              /* 너무 깊어졌으면 이 구간은 힙 정렬 */
            heapSort(A, lo, hi, cmp);
            return;
        }
        depth--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽은 재귀, 큰 쪽은 반복문으로 처리 */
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
    for (int m = n; m > 1; m >>= 1) lg++;      /* lg = floor(log2 n) */
    introLoop(A, 0, n - 1, 2 * lg, cmp);
}

/* ===================== 검사 코드 ===================== */

#define N 20000

static long long g_count;
static double g_limit;

static int cmp_int(int a, int b) { g_count++; return (a > b) - (a < b); }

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
static int cmp_adv_counted(int x, int y) { g_count++; return cmp_adv(x, y); }

static int cmp_qsort(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static unsigned int rng = 2463534242u;
static unsigned int next_rand(void) {      /* xorshift32 */
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static int report(const char* name, int sorted) {
    int pass = sorted && g_count <= g_limit;
    printf("%-28s cmp %9lld  sorted:%s  %s\n",
           name, g_count, sorted ? "yes" : "NO", pass ? "PASS" : "FAIL");
    return pass;
}

static int check(const char* name, int A[], int n) {
    int* ref = malloc(sizeof(int) * n);
    memcpy(ref, A, sizeof(int) * n);
    qsort(ref, n, sizeof(int), cmp_qsort);

    g_count = 0;
    introSort(A, n, cmp_int);
    int sorted = memcmp(A, ref, sizeof(int) * n) == 0;
    free(ref);
    return report(name, sorted);
}

int main(void) {
    int n = N;
    int* A = malloc(sizeof(int) * n);
    int all = 1;
    g_limit = 4.0 * n * log2((double)n);
    printf("limit: 4 N log2 N = %.0f\n", g_limit);

    /* 1. 무작위 순열 */
    for (int i = 0; i < n; i++) A[i] = i + 1;
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(next_rand() % (unsigned)(i + 1));
        swap(&A[i], &A[j]);
    }
    all &= check("1. random permutation", A, n);

    /* 2. 이미 정렬됨 */
    for (int i = 0; i < n; i++) A[i] = i + 1;
    all &= check("2. sorted", A, n);

    /* 3. 역순 */
    for (int i = 0; i < n; i++) A[i] = n - i;
    all &= check("3. reversed", A, n);

    /* 4. 모두 같은 값 */
    for (int i = 0; i < n; i++) A[i] = 7;
    all &= check("4. all equal", A, n);

    /* 5. 1, 2, ..., N/2, N/2, ..., 1 */
    for (int i = 0; i < n / 2; i++) A[i] = i + 1;
    for (int i = n / 2; i < n; i++) A[i] = n - i;
    all &= check("5. organ pipe", A, n);

    /* 6. 머서의 세 값 중앙값 킬러 수열 (k = N/2, k는 짝수) */
    {
        int k = n / 2;
        for (int i = 1; i <= k; i++) {
            if (i % 2 == 1) { A[i - 1] = i; A[i] = k + i; }
            A[k + i - 1] = 2 * i;
        }
    }
    all &= check("6. Musser median-of-3 killer", A, n);

    /* 7. 맥길로이 적대적 비교 함수 */
    val = malloc(sizeof(int) * n);
    gas = n; nsolid = 0; candidate = 0;
    for (int i = 0; i < n; i++) { val[i] = gas; A[i] = i; }
    g_count = 0;
    introSort(A, n, cmp_adv_counted);
    {
        int sorted = 1;
        for (int i = 1; i < n; i++)
            if (val[A[i - 1]] > val[A[i]]) { sorted = 0; break; }
        all &= report("7. McIlroy adversary", sorted);
    }

    free(val);
    free(A);
    printf(all ? "ALL PASS\n" : "SOME FAILED\n");
    return all ? 0 : 1;
}
```

컴파일은 `gcc -O2 -std=c99 introsort.c -o introsort -lm`처럼 하면 됩니다(`log2` 때문에 `-lm`이 필요합니다).

맥길로이 검사는 비교하는 순간에 값이 정해지므로, 정렬이 끝난 뒤 `val[A[i]]`가 오름차순인지로 확인합니다. 끝까지 값이 정해지지 않은 원소(`val == gas`)는 서로 같은 값으로 취급되고 맨 뒤에 모이므로 이 검사로 충분합니다.

## 비교 횟수가 기준 아래로 들어오는 근거

기준은 4 × 20,000 × log₂20,000 ≈ **1,143,000회**입니다. 아래 숫자는 제가 직접 실행해서 얻은 값이 아니라 코드 구조로 계산한 최악의 상한입니다. 실제 숫자는 위 검사 코드를 돌려 확인해 주세요.

**퀵 정렬 부분**
- 크기 m인 구간 하나를 분할하는 데 드는 비교는 세 값 중앙값 3회와 두 포인터 이동 m−1회 이하를 합쳐 m+2회 이하입니다(두 포인터가 엇갈리는 폭은 1칸을 넘지 않습니다).
- 한 원소가 참여하는 분할은 깊이 한도 때문에 최대 28번입니다. 구간 크기가 17 이상이므로 원소 하나가 떠안는 몫은 28 + 2(1/17 + … + 1/44) ≈ 30회 이하입니다.
- 따라서 30 × 20,000 = **약 60만 회 이하**입니다.

**마무리 부분**(원소마다 힙 정렬이나 삽입 정렬 중 하나만 거칩니다)
- 힙 정렬(크기 20,000 전체가 들어온다고 가정)은 내려가기가 Σ⌊log₂k⌋ ≈ 24.7만 회, 이분 탐색이 한 번에 4회 이하라 정렬 단계에서 8만 회, 힙 만들기가 약 4만 회입니다. 합쳐서 **약 37만 회 이하**이고, 원소 하나로 치면 약 19회입니다.
- 삽입 정렬은 원소 하나에 7.5회 이하라 힙 정렬보다 작습니다.

**합계는 최악에도 약 97만 회**로, 기준보다 15% 정도 여유가 있습니다. 같은 계산을 보통 힙 정렬(한 층에 비교 2번)로 하면 힙 쪽만 최대 약 53만 회가 되어 합계가 기준을 넘을 수 있습니다. 그래서 bottom-up에 이분 탐색을 더한 힙 정렬을 썼습니다.

입력별로 예상되는 결과는 다음과 같습니다(역시 계산으로 잡은 대략적인 값입니다).

| 입력 | 어떻게 흘러가는지 | 비교 횟수 예상 |
|---|---|---|
| 1. 무작위 | 퀵 정렬이 거의 다 처리 | 약 30~40만 회 |
| 2. 정렬됨 / 3. 역순 | 가운데 값이 피벗이 되어 정확히 반씩 나뉨 | 약 25~30만 회 |
| 4. 모두 같음 | Hoare 분할이 가운데에서 만나 반씩 나뉨 | 약 30만 회 |
| 5. 올라갔다 내려감 | 이 코드의 세 값(왼쪽, 가운데, 오른쪽)에서 피벗이 최솟값 쪽으로 잡혀 한쪽으로 쏠림. 깊이 한도에 걸려 힙 정렬로 넘어감 | 최악 상한(약 97만 회) 이내 |
| 6. 머서 킬러 | 피벗이 매번 나쁘게 잡혀도 28층에서 힙 정렬로 넘어감 | 최악 상한 이내 |
| 7. 맥길로이 | 퀵 정렬을 N²으로 만드는 비교 함수지만, 28층 이후는 힙 정렬이라 더 길어지지 않음 | 최악 상한 이내 |

5번처럼 피벗이 한쪽으로 쏠리는 입력을 퀵 정렬 단계에서부터 잘 나누고 싶다면, 피벗 후보를 늘리는 방법(예: 9개 값의 중앙값)도 있습니다. 다만 이번 요구 사항인 비교 횟수 상한은 깊이 제한과 힙 정렬만으로 보장되므로 위 코드에는 넣지 않았습니다.
