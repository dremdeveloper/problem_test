인트로 정렬로 바꾸면서 두 가지를 함께 손봤습니다. 먼저 원래 코드가 어디서 느려지는지 정리하고, 그다음 코드와 테스트 코드를 드리겠습니다.

## 원래 코드에서 손볼 곳

**1. 세 값의 중앙값이 통하지 않는 입력**

머서의 킬러 수열, 맥길로이 적대적 비교 함수, 그리고 5번 산 모양 배열이 여기에 해당합니다. 산 모양 배열을 예로 들면 `A[left] = 1`, `A[mid] = N/2`, `A[right] = 1`이라서 세 값의 중앙값이 1, 즉 최솟값이 피벗이 됩니다. 이렇게 매번 한쪽 끝 근처 값이 피벗으로 뽑히면 분할할 때마다 원소가 한두 개씩만 줄어서 비교 횟수가 N²에 가까워집니다. 이 문제는 재귀 깊이에 상한을 두고, 상한에 닿으면 그 구간을 힙 정렬로 넘기는 인트로 정렬로 막습니다.

**2. 같은 값을 한쪽으로 몰아 버리는 로무토 분할**

원래 `partition`은 `cmp(A[j], pivot) < 0`인 원소만 왼쪽으로 보냅니다. 모든 값이 같은 배열이면 왼쪽으로 가는 원소가 하나도 없어서 매번 `p = left`가 되고, 오른쪽 구간은 N-1, N-2, …로 한 개씩만 줄어듭니다. 인트로 정렬의 깊이 제한으로도 막히기는 하지만, 그보다 3-way 분할(작다, 같다, 크다 세 구역으로 나누는 분할)을 쓰는 편이 훨씬 낫습니다. 같은 값들이 가운데 구역에 한 번에 모이고 다시는 재귀로 들어가지 않으니, 모든 값이 같은 배열은 분할 한 번(비교 약 2만 회)으로 끝납니다. `cmp`가 음수, 0, 양수를 한 번에 알려 주기 때문에 원소 하나당 `cmp`를 딱 한 번만 부르면 됩니다.

## 비교 횟수 한도를 맞추는 방법

N = 20,000이면 log₂N ≈ 14.29이고, 한도는 4 × N log₂N ≈ 1,143,000회입니다.

- **깊이 제한**: 2 × ⌊log₂N⌋ = 28로 잡았습니다. 분할 한 번에서 각 원소는 피벗과 한 번씩만 비교되므로, 힙 정렬로 넘어가기 전까지 퀵 정렬 단계의 비교는 최악이어도 약 28 × N ≈ 56만 회입니다(세 값의 중앙값을 고르는 비교는 분할마다 3회라 작은 몫입니다).
- **힙 정렬은 bottom-up 방식**: 보통의 힙 정렬은 한 단계 내려갈 때마다 "두 자식 중 큰 쪽 고르기"와 "내려가는 값과 비교하기"로 두 번씩 비교해서 최악 약 2N log₂N ≈ 57만 회가 듭니다. 퀵 정렬 단계 56만 회에 이것을 더하면 약 113만 회로, 맥길로이 적대적 입력에서 한도에 너무 바짝 붙습니다. 그래서 큰 자식 쪽으로 잎까지 먼저 내려간 다음(단계마다 비교 1회), 거꾸로 올라오면서 값이 들어갈 자리를 찾는 bottom-up 힙 정렬을 썼습니다. 이 방식은 보통 N log₂N 정도의 비교로 끝나고, 알려진 최악 상한도 약 1.5N log₂N(≈ 43만)입니다.
- 정리하면 최악인 경우도 대략 56만 + 43만 + 힙 만들기 몇만 회로 100만 회 안팎이고, 한도 114만 회 안에 들어옵니다.
- 원소가 16개 이하인 작은 구간은 삽입 정렬로 마무리합니다. 구간이 작으니 최악이어도 원소당 비교 7~8회 수준입니다.
- 두 구간 중 작은 쪽만 재귀로 부르고 큰 쪽은 반복문으로 처리해서 실제 호출 스택은 O(log N)으로 유지합니다. 깊이 카운터는 양쪽 모두 같은 값을 물려받으므로 깊이 제한은 그대로 동작합니다.

## 코드 (인트로 정렬 + 테스트)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ===================== 인트로 정렬 ===================== */

#define INSERTION_THRESHOLD 16

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

static int floorLog2(int n) {
    int k = 0;
    while (n > 1) { n >>= 1; k++; }
    return k;
}

/* A[left..right] 삽입 정렬 */
static void insertionSort(int A[], int left, int right, int (*cmp)(int, int)) {
    for (int i = left + 1; i <= right; i++) {
        int x = A[i];
        int j = i - 1;
        while (j >= left && cmp(A[j], x) > 0) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = x;
    }
}

/* bottom-up sift-down: B[0..m-1]이 최대 힙이 되도록 B[root]를 내린다 */
static void siftDown(int B[], int root, int m, int (*cmp)(int, int)) {
    int x = B[root];
    int j = root;

    /* 1) 큰 자식 쪽으로 잎까지 내려간다 (단계마다 비교 1회) */
    while (2 * j + 2 < m) {
        int c = 2 * j + 1;
        if (cmp(B[c + 1], B[c]) > 0) c++;
        j = c;
    }
    if (2 * j + 1 < m) j = 2 * j + 1;   /* 왼쪽 자식만 있는 경우 */

    /* 2) 잎에서 위로 올라오며 x가 들어갈 자리를 찾는다 */
    while (j > root && cmp(B[j], x) < 0) j = (j - 1) / 2;

    /* 3) x를 j에 넣고, root ~ j 경로의 원소를 한 칸씩 위로 올린다 */
    int t = B[j];
    B[j] = x;
    while (j > root) {
        j = (j - 1) / 2;
        int t2 = B[j];
        B[j] = t;
        t = t2;
    }
}

/* B[0..m-1] 힙 정렬 */
static void heapSort(int B[], int m, int (*cmp)(int, int)) {
    for (int i = m / 2 - 1; i >= 0; i--) siftDown(B, i, m, cmp);
    for (int end = m - 1; end > 0; end--) {
        swap(&B[0], &B[end]);
        siftDown(B, 0, end, cmp);
    }
}

/* 세 값의 중앙값 피벗 + 3-way 분할
   끝나면 A[left..lt-1] < 피벗, A[lt..gt] == 피벗, A[gt+1..right] > 피벗 */
static void partition3(int A[], int left, int right,
                       int* plt, int* pgt, int (*cmp)(int, int)) {
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swap(&A[right], &A[mid]);
    swap(&A[left], &A[mid]);            /* 중앙값을 맨 앞으로 */

    int pv = A[left];
    int lt = left, i = left + 1, gt = right;
    while (i <= gt) {
        int c = cmp(A[i], pv);          /* 원소당 cmp 1회 */
        if (c < 0)      { swap(&A[lt], &A[i]); lt++; i++; }
        else if (c > 0) { swap(&A[i], &A[gt]); gt--; }
        else            { i++; }
    }
    *plt = lt;
    *pgt = gt;
}

static void introLoop(int A[], int left, int right, int depth,
                      int (*cmp)(int, int)) {
    while (right - left + 1 > INSERTION_THRESHOLD) {
        if (depth == 0) {               /* 너무 깊어졌으면 힙 정렬로 */
            heapSort(A + left, right - left + 1, cmp);
            return;
        }
        depth--;

        int lt, gt;
        partition3(A, left, right, &lt, &gt, cmp);

        /* 작은 쪽은 재귀, 큰 쪽은 반복 */
        if (lt - left < right - gt) {
            introLoop(A, left, lt - 1, depth, cmp);
            left = gt + 1;
        } else {
            introLoop(A, gt + 1, right, depth, cmp);
            right = lt - 1;
        }
    }
    if (left < right) insertionSort(A, left, right, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    introLoop(A, 0, n - 1, 2 * floorLog2(n), cmp);
}

/* ===================== 테스트 ===================== */

static long long ncmp;

static int cmp_int(int a, int b) {
    ncmp++;
    return (a > b) - (a < b);
}

static int cmp_qsort(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static double limitOf(int n) { return 4.0 * n * log2((double)n); }

static void runTest(const char* name, int A[], int n) {
    int* ref = malloc(sizeof(int) * n);
    memcpy(ref, A, sizeof(int) * n);
    qsort(ref, n, sizeof(int), cmp_qsort);   /* 정답 비교용 */

    ncmp = 0;
    introSort(A, n, cmp_int);

    int sortedOk = memcmp(A, ref, sizeof(int) * n) == 0;
    double limit = limitOf(n);
    printf("%-16s cmp = %9lld / 한도 %9.0f  %s  %s\n", name, ncmp, limit,
           sortedOk ? "정렬 OK" : "정렬 실패",
           ncmp <= limit ? "한도 OK" : "한도 초과");
    free(ref);
}

/* 맥길로이 적대적 비교 함수 (호출 횟수만 세도록 ncmp++ 추가) */
static int *val, gas, nsolid, candidate;
static int cmp_adv(int x, int y) {
    ncmp++;
    if (val[x] == gas && val[y] == gas) {
        if (x == candidate) val[x] = nsolid++;
        else val[y] = nsolid++;
    }
    if (val[x] == gas) candidate = x;
    else if (val[y] == gas) candidate = y;
    return (val[x] > val[y]) - (val[x] < val[y]);
}

static void runAdversary(int n) {
    int* A = malloc(sizeof(int) * n);
    int* seen = calloc(n, sizeof(int));
    val = malloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) { A[i] = i; val[i] = n; }
    gas = n; nsolid = 0; candidate = 0;

    ncmp = 0;
    introSort(A, n, cmp_adv);

    int ok = 1;
    for (int i = 0; i < n; i++) {               /* 원소 번호가 하나씩 다 있는지 */
        if (A[i] < 0 || A[i] >= n || seen[A[i]]++) ok = 0;
    }
    for (int i = 1; i < n && ok; i++) {         /* 정해진 값 순서대로인지 */
        if (val[A[i - 1]] > val[A[i]]) ok = 0;
    }
    double limit = limitOf(n);
    printf("%-16s cmp = %9lld / 한도 %9.0f  %s  %s\n", "7. McIlroy", ncmp, limit,
           ok ? "정렬 OK" : "정렬 실패",
           ncmp <= limit ? "한도 OK" : "한도 초과");
    free(A); free(seen); free(val);
}

int main(void) {
    const int N = 20000;
    int* A = malloc(sizeof(int) * N);

    /* 1. 무작위 순열 */
    srand(12345);
    for (int i = 0; i < N; i++) A[i] = i + 1;
    for (int i = N - 1; i > 0; i--) {
        int r = (int)((((unsigned)rand() << 15) | (unsigned)rand()) % (unsigned)(i + 1));
        swap(&A[i], &A[r]);
    }
    runTest("1. 무작위", A, N);

    /* 2. 정렬됨 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    runTest("2. 정렬됨", A, N);

    /* 3. 역순 */
    for (int i = 0; i < N; i++) A[i] = N - i;
    runTest("3. 역순", A, N);

    /* 4. 모두 같은 값 */
    for (int i = 0; i < N; i++) A[i] = 7;
    runTest("4. 모두 같음", A, N);

    /* 5. 1, 2, ..., N/2, N/2, ..., 1 */
    for (int i = 0; i < N / 2; i++) A[i] = i + 1;
    for (int i = 0; i < N / 2; i++) A[N / 2 + i] = N / 2 - i;
    runTest("5. 산 모양", A, N);

    /* 6. 머서의 세 값 중앙값 킬러 수열 (N = 2k)
          앞쪽 k개: i가 홀수면 i, 짝수면 k + i - 1  (i = 1..k)
          뒤쪽 k개: 2, 4, 6, ..., 2k
          예) k = 4 → 1 5 3 7 2 4 6 8 */
    {
        int k = N / 2;
        for (int i = 1; i <= k; i++) {
            A[i - 1]     = (i % 2 == 1) ? i : k + i - 1;
            A[k + i - 1] = 2 * i;
        }
    }
    runTest("6. Musser 킬러", A, N);

    /* 7. 맥길로이 적대적 비교 함수 */
    runAdversary(N);

    free(A);
    return 0;
}
```

컴파일은 `gcc -O2 -o intro intro.c -lm`처럼 하면 됩니다(`log2` 때문에 `-lm`이 필요합니다).

## 입력별로 예상되는 모습

여기서는 직접 실행해 보지 못해서 아래 숫자는 계산으로 어림한 값입니다. 정확한 횟수는 위 테스트를 돌려서 확인해 주세요.

- **무작위, 정렬됨, 역순**: 세 값의 중앙값이 잘 통하는 입력이라 깊이 제한에 거의 닿지 않고, 20만~40만 회 정도로 예상합니다.
- **모두 같은 값**: 3-way 분할 한 번으로 모든 원소가 "같다" 구역에 들어가서 약 2만 회로 끝납니다.
- **산 모양, 머서 킬러, 맥길로이**: 피벗이 계속 한쪽으로 치우칠 수 있는 입력입니다. 이 경우에는 깊이 28에서 힙 정렬로 넘어가므로, 앞에서 계산한 대로 최악이어도 대략 100만 회 안팎에서 멈춥니다. 맥길로이 함수는 어떤 퀵 정렬이든 피벗을 최대한 나쁘게 만들도록 값을 정하므로, 일곱 가지 중 한도에 가장 가깝게 나올 입력입니다.

## 한도를 더 여유 있게 하고 싶다면

맥길로이 입력의 비교 횟수는 대부분 "깊이 제한 × N"에서 나옵니다. 여유가 더 필요하면 깊이 제한을 `2 * floorLog2(n)`에서 `floorLog2(n)`이나 `3 * floorLog2(n) / 2`로 줄이면 됩니다. 이렇게 줄여도 정렬은 그대로 맞고, 최악의 비교 횟수는 깊이 × N만큼 바로 줄어듭니다. 대신 무작위 입력에서도 가끔 힙 정렬로 넘어가는 구간이 생겨서 평균 속도는 조금 손해를 볼 수 있습니다. 힙 정렬 자체는 이미 bottom-up 방식이라 거기서 더 줄일 몫은 크지 않습니다.
