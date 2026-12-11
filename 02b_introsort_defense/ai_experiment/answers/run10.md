## 원래 코드가 N²이 되는 이유

원래 코드에는 문제가 두 가지 있습니다.

1. **분할(Lomuto 방식)이 같은 값을 처리하지 못합니다.** 모든 값이 같은 배열에서는 `cmp(A[j], pivot) < 0`이 한 번도 참이 되지 않습니다. 그래서 `i`가 `left - 1`에 머물고 피벗이 항상 맨 왼쪽(`p = left`)에 놓입니다. 매번 원소 하나만 떨어져 나가니 비교 횟수는 N²/2, 재귀 깊이는 N이 됩니다.
2. **세 값의 중앙값만으로는 최악을 막지 못합니다.** 올라갔다 내려가는 배열, 머서의 킬러 수열, 맥길로이 적대 비교 함수는 모두 피벗이 계속 구간의 끝 쪽 값이 되도록 만듭니다. 이때 한 단계에서 원소가 두세 개씩만 줄어듭니다.

그래서 다음과 같이 고쳤습니다.

- **깊이 제한**: 분할할 때마다 깊이 예산을 하나씩 줄이고, 예산 `2⌊log₂N⌋`(N = 20,000이면 28)을 다 쓰면 그 구간은 힙 정렬로 넘깁니다. 이것이 인트로 정렬의 핵심입니다.
- **분할 방식 교체**: 같은 값에서 양쪽 포인터가 모두 멈추는 Hoare(Sedgewick) 방식으로 바꿨습니다. 모든 값이 같아도 구간이 반으로 나뉘어 N log N에 끝납니다. 세 값의 중앙값 정렬 결과 `A[lo] ≤ 피벗 ≤ A[hi]`가 보초 역할을 해서 안쪽 루프에 범위 검사가 필요 없습니다.
- **상향식(bottom-up) 힙 정렬**: 보통 힙 정렬은 한 층 내려갈 때마다 비교를 두 번 하므로 약 2N log₂N 번을 비교합니다. 적대적 입력에서는 퀵 정렬 단계가 이미 약 28 × N ≈ 56만 번을 쓰기 때문에, 보통 힙 정렬을 붙이면 합계가 114만 근처까지 올라가 아슬아슬합니다. 상향식 힙 정렬은 큰 자식을 따라 잎까지 한 층에 한 번씩만 비교하며 내려간 뒤, 넣을 자리를 아래에서 위로 찾습니다. 그래서 평균 약 N log₂N, 최악 1.5N log₂N 정도로 비교가 줄어듭니다.
- **작은 구간은 삽입 정렬**: 16개 이하 구간은 삽입 정렬로 마무리합니다.
- **작은 쪽만 재귀**: 작은 쪽만 재귀로 부르고 큰 쪽은 반복문으로 처리해서 호출 스택 깊이를 log N 이하로 묶었습니다.

원소끼리의 비교는 삽입 정렬, 분할, 힙 정렬 모두 `cmp`로만 합니다.

## 인트로 정렬 코드

```c
#define INSERTION_THRESHOLD 16

typedef int (*CmpFn)(int, int);

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* ---------- 삽입 정렬: A[lo..hi] ---------- */
static void insertionSort(int A[], int lo, int hi, CmpFn cmp) {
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

/* ---------- 상향식 힙 정렬 ---------- */
/* B[k]에 있는 원소를 크기 n인 최대 힙 안의 제자리로 내린다. */
static void siftDownBottomUp(int B[], int k, int n, CmpFn cmp) {
    int x = B[k];
    int j = k;

    /* 1) 큰 자식을 따라 잎까지 내려간다 (한 층에 비교 1번) */
    while (2 * j + 2 < n) {
        int c = 2 * j + 1;
        if (cmp(B[c], B[c + 1]) < 0) c++;
        j = c;
    }
    if (2 * j + 1 < n) j = 2 * j + 1;      /* 자식이 하나뿐인 마지막 노드 */

    /* 2) 잎에서 위로 올라가며 x 이상인 첫 자리를 찾는다 */
    while (j > k && cmp(B[j], x) < 0) j = (j - 1) / 2;

    /* 3) k ~ j 경로의 원소를 한 칸씩 위로 올리고 x를 j에 놓는다 */
    int t = B[j];
    B[j] = x;
    while (j > k) {
        j = (j - 1) / 2;
        int u = B[j];
        B[j] = t;
        t = u;
    }
}

/* A[lo..hi]를 힙 정렬 */
static void heapSort(int A[], int lo, int hi, CmpFn cmp) {
    int* B = A + lo;
    int n = hi - lo + 1;

    for (int k = n / 2 - 1; k >= 0; k--)           /* 힙 만들기 */
        siftDownBottomUp(B, k, n, cmp);

    for (int end = n - 1; end > 0; end--) {         /* 최댓값을 뒤로 보내기 */
        swap(&B[0], &B[end]);
        siftDownBottomUp(B, 0, end, cmp);
    }
}

/* ---------- 세 값의 중앙값 + Hoare 분할 ---------- */
/* 구간 크기가 4 이상일 때만 부른다. 피벗의 최종 위치를 돌려준다. */
static int partitionMed3(int A[], int lo, int hi, CmpFn cmp) {
    int mid = lo + (hi - lo) / 2;

    /* A[lo] <= A[mid] <= A[hi]가 되도록 세 값을 정렬 */
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi],  A[lo]) < 0) swap(&A[hi],  &A[lo]);
    if (cmp(A[hi],  A[mid]) < 0) swap(&A[hi], &A[mid]);

    /* 중앙값(피벗)을 hi-1로 옮긴다. A[lo]와 A[hi-1]이 보초가 된다. */
    swap(&A[mid], &A[hi - 1]);
    int pivot = A[hi - 1];

    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) ;   /* 피벗 이상에서 멈춤 (늦어도 hi-1) */
        while (cmp(pivot, A[--j]) < 0) ;   /* 피벗 이하에서 멈춤 (늦어도 lo)   */
        if (i >= j) break;
        swap(&A[i], &A[j]);                /* 같은 값도 교환 -> 고르게 나뉨 */
    }
    swap(&A[i], &A[hi - 1]);               /* 피벗을 제자리로 */
    return i;
}

/* ---------- 인트로 정렬 본체 ---------- */
static void introLoop(int A[], int lo, int hi, int depthLimit, CmpFn cmp) {
    while (hi - lo + 1 > INSERTION_THRESHOLD) {
        if (depthLimit == 0) {             /* 너무 깊어졌으면 힙 정렬로 전환 */
            heapSort(A, lo, hi, cmp);
            return;
        }
        depthLimit--;

        int p = partitionMed3(A, lo, hi, cmp);

        /* 작은 쪽은 재귀, 큰 쪽은 반복 -> 스택 깊이 O(log N) */
        if (p - lo < hi - p) {
            introLoop(A, lo, p - 1, depthLimit, cmp);
            lo = p + 1;
        } else {
            introLoop(A, p + 1, hi, depthLimit, cmp);
            hi = p - 1;
        }
    }
    insertionSort(A, lo, hi, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int depthLimit = 0;
    for (int k = n; k > 1; k >>= 1) depthLimit += 2;   /* 2 * floor(log2 n) */
    introLoop(A, 0, n - 1, depthLimit, cmp);
}
```

## 비교 횟수가 기준 안에 드는 이유

기준은 4 × N log₂N = 4 × 20,000 × 14.29 ≈ 1,143,000회입니다.

- **무난한 입력(무작위, 정렬됨, 역순, 모두 같은 값)**: 분할이 고르게 되므로 비교 횟수는 대략 1~1.3 × N log₂N, 즉 20만~40만 회 정도로 예상합니다. 모두 같은 값은 Hoare 분할 덕분에 정확히 반씩 나뉩니다.
- **최악 쪽(올라갔다 내려가는 배열, 머서 킬러, 맥길로이 적대 비교)**: 퀵 정렬 단계는 깊이 28에서 끊깁니다. 한 단계의 분할 비용은 구간 크기 + 2 정도이므로 이 단계에서 최대 약 28 × 20,000 ≈ 56만 회를 씁니다. 남은 2만 개 가까운 구간은 상향식 힙 정렬로 가는데, 최악이 1.5N log₂N + 2N ≈ 47만 회입니다. 합쳐도 약 103만 회로 기준보다 낮습니다. 보통 힙 정렬(≈ 2N log₂N ≈ 57만)을 썼다면 합계가 기준에 바짝 붙기 때문에 상향식 힙 정렬을 썼습니다.

이 수치는 계산으로 낸 예상치이고 제가 직접 실행해 본 결과는 아닙니다. 아래 테스트 코드로 일곱 가지 입력을 모두 돌려 확인해 보시길 권합니다.

## 테스트 코드

`introSort` 코드 아래에 붙여서 `gcc -O2 intro.c -o intro -lm`으로 빌드하면 됩니다. 맥길로이 비교 함수는 주신 코드를 그대로 두고, 횟수를 세는 래퍼만 씌웠습니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define N 20000

static long long ncmp;

/* 일반 정수 비교 (횟수 카운트) */
static int cmp_int(int a, int b) { ncmp++; return (a > b) - (a < b); }

/* 맥길로이 적대적 비교 함수 (주신 코드 그대로) */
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
static int cmp_adv_counted(int x, int y) { ncmp++; return cmp_adv(x, y); }

static int qcmp(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static void report(const char* name, int n, int ok) {
    double limit = 4.0 * n * log2((double)n);
    printf("%-22s cmp = %9lld  limit = %9.0f  %s  %s\n",
           name, ncmp, limit,
           ncmp <= limit ? "OK  " : "OVER",
           ok ? "sorted" : "WRONG");
}

/* 입력 1~6: 일반 값 배열 */
static void runValues(const char* name, int* A, int n) {
    int* ref = malloc(n * sizeof *ref);
    memcpy(ref, A, n * sizeof *A);
    qsort(ref, n, sizeof *ref, qcmp);

    ncmp = 0;
    introSort(A, n, cmp_int);
    report(name, n, memcmp(A, ref, n * sizeof *A) == 0);
    free(ref);
}

/* 머서의 세 값 중앙값 킬러 수열 (n은 4의 배수) */
static void musserKiller(int* a, int n) {
    int k = n / 2;
    for (int i = 1; i <= k; i++) {
        if (i % 2 == 1) { a[i - 1] = i; a[i] = k + i; }
        a[k + i - 1] = 2 * i;
    }
}

int main(void) {
    static int A[N];
    int n = N;

    /* 1. 무작위 순열 */
    for (int i = 0; i < n; i++) A[i] = i + 1;
    srand(12345);
    for (int i = n - 1; i > 0; i--) {
        int r = (int)((((unsigned)rand() << 15) ^ (unsigned)rand()) % (unsigned)(i + 1));
        swap(&A[i], &A[r]);
    }
    runValues("1. random", A, n);

    /* 2. 정렬된 배열 */
    for (int i = 0; i < n; i++) A[i] = i + 1;
    runValues("2. sorted", A, n);

    /* 3. 역순 */
    for (int i = 0; i < n; i++) A[i] = n - i;
    runValues("3. reversed", A, n);

    /* 4. 모두 같은 값 */
    for (int i = 0; i < n; i++) A[i] = 7;
    runValues("4. all equal", A, n);

    /* 5. 1, 2, ..., N/2, N/2, ..., 1 */
    for (int i = 0; i < n / 2; i++) A[i] = i + 1;
    for (int i = n / 2; i < n; i++) A[i] = n - i;
    runValues("5. organ pipe", A, n);

    /* 6. 머서 킬러 수열 */
    musserKiller(A, n);
    runValues("6. Musser killer", A, n);

    /* 7. 맥길로이 적대적 비교 함수 */
    val = malloc(n * sizeof *val);
    for (int i = 0; i < n; i++) { val[i] = n; A[i] = i; }
    gas = n; nsolid = 0; candidate = 0;
    ncmp = 0;
    introSort(A, n, cmp_adv_counted);
    int ok = 1;
    for (int i = 1; i < n; i++)
        if (val[A[i - 1]] > val[A[i]]) { ok = 0; break; }
    report("7. McIlroy adversary", n, ok);
    free(val);

    return 0;
}
```

7번 정렬 결과는 정렬이 끝난 뒤 `val[A[i]]`가 오름차순인지로 확인합니다. 적대 함수는 비교하는 순간에 값을 정하지만 한 번 정한 값은 바꾸지 않습니다. 그래서 정렬이 보았던 비교 결과와 최종 `val`은 서로 어긋나지 않습니다.

참고로 머서 킬러 수열은 특정한 세 값 중앙값 퀵 정렬(SGI STL 방식)을 겨냥해 만든 입력이라, 이 코드의 분할에서는 그만큼 나쁘게 동작하지 않을 수도 있습니다. 어느 쪽이든 깊이 제한이 있으니 위에서 계산한 상한을 넘지 않습니다.
