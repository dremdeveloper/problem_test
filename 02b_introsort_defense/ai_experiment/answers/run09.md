원래 코드가 N²까지 느려지는 이유는 두 가지입니다.

1. **같은 값이 많을 때**: `partition`은 `cmp(A[j], pivot) < 0`일 때만 왼쪽으로 보내는 로무토(Lomuto) 방식입니다. 모든 값이 같으면 아무것도 왼쪽으로 가지 않으므로 매번 `p = left`가 되고, 구간은 한 칸씩만 줄어듭니다. N = 20,000이면 비교가 약 N²/2 = 2억 회입니다.
2. **적대적인 입력일 때**: 머서의 킬러 수열이나 맥길로이의 적대적 비교 함수를 만나면 세 값의 중앙값을 써도 분할이 계속 한쪽으로 쏠립니다. 재귀 깊이에 제한이 없어서 이것도 N²이 됩니다.

그래서 아래와 같이 고쳤습니다.

- **분할 방식 변경**: 피벗과 **같은** 원소에서도 멈추는 호어(Hoare) 방식 분할로 바꿨습니다. 양쪽 포인터가 같은 값에서 멈춰 서로 교환하므로, 모든 값이 같은 배열은 정확히 반으로 나뉘어 N log N이 됩니다.
- **깊이 제한**: 재귀 깊이 제한을 2⌊log₂N⌋(N = 20,000이면 28)로 두고, 이 제한을 넘는 구간은 힙 정렬로 넘깁니다. 이것이 인트로 정렬의 핵심입니다.
- **상향식 힙 정렬**: 힙 정렬은 비교를 적게 쓰는 **상향식(bottom-up) 힙 정렬**로 썼습니다. 보통 힙 정렬은 한 층 내려갈 때마다 비교를 2번 해서 약 2N log₂N 회를 씁니다. 상향식은 "더 큰 자식 고르기"만 1번 하며 잎까지 내려간 뒤 제자리를 찾아 조금 거슬러 올라가므로 약 N log₂N 회로 끝납니다. 맥길로이 입력처럼 28단계 분할(약 28N 회)을 다 쓴 다음에 힙 정렬로 넘어가는 경우에도 여유를 남기려고 이렇게 했습니다.
- **재귀 스택 줄이기**: 분할한 뒤 작은 쪽만 재귀로 부르고 큰 쪽은 반복문으로 처리해서 호출 스택이 O(log N)을 넘지 않게 했습니다.
- **cmp만 사용**: 원소끼리의 비교는 힙 정렬을 포함해 모든 곳에서 `cmp`로만 합니다.

## 인트로 정렬 코드

```c
static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* A[a] <= A[b] <= A[c]가 되도록 세 칸을 정렬 (비교 2~3회) */
static void sort3(int A[], int a, int b, int c, int (*cmp)(int, int)) {
    if (cmp(A[b], A[a]) < 0) swap(&A[a], &A[b]);
    if (cmp(A[c], A[b]) < 0) {
        swap(&A[b], &A[c]);
        if (cmp(A[b], A[a]) < 0) swap(&A[a], &A[b]);
    }
}

/* ---------- 상향식(bottom-up) 힙 정렬: B[0..n-1] ---------- */

/* start 위치의 원소를 힙 안 제자리로 내린다.
   1) 빈자리(hole)를 '더 큰 자식' 쪽으로 잎까지 끌어내린다 (층마다 비교 1회).
   2) 잎에서 원래 원소 x가 들어갈 자리까지 거슬러 올라간다 (보통 1~2회). */
static void siftDown(int B[], int start, int n, int (*cmp)(int, int)) {
    int x = B[start];
    int hole = start;
    for (;;) {
        int child = 2 * hole + 1;
        if (child >= n) break;
        if (child + 1 < n && cmp(B[child], B[child + 1]) < 0) child++;
        B[hole] = B[child];
        hole = child;
    }
    while (hole > start) {
        int parent = (hole - 1) / 2;
        if (cmp(B[parent], x) < 0) {
            B[hole] = B[parent];
            hole = parent;
        } else {
            break;
        }
    }
    B[hole] = x;
}

static void heapSort(int B[], int n, int (*cmp)(int, int)) {
    for (int i = n / 2 - 1; i >= 0; i--)        /* 최대 힙 만들기 */
        siftDown(B, i, n, cmp);
    for (int end = n - 1; end > 0; end--) {     /* 가장 큰 값을 뒤로 보내기 */
        swap(&B[0], &B[end]);
        siftDown(B, 0, end, cmp);
    }
}

/* ---------- 세 값의 중앙값 + 호어 방식 분할: A[lo..hi], 길이 4 이상 ---------- */

static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    sort3(A, lo, mid, hi, cmp);        /* A[lo] <= A[mid] <= A[hi] */
    swap(&A[mid], &A[hi - 1]);         /* 피벗(중앙값)을 hi-1에 둔다 */
    int pivot = A[hi - 1];

    /* A[lo] <= pivot, A[hi-1] == pivot 이 보초 역할을 하므로 범위 검사가 필요 없다.
       pivot과 '같은' 원소에서도 멈추므로 같은 값이 많아도 반반으로 나뉜다. */
    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) {}
        while (cmp(pivot, A[--j]) < 0) {}
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);           /* 피벗을 최종 위치로 */
    return i;                          /* A[lo..i-1] <= A[i] <= A[i+1..hi] */
}

/* ---------- 인트로 정렬 본체 ---------- */

static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > 3) {
        if (depth == 0) {                       /* 너무 깊어졌으면 힙 정렬로 */
            heapSort(A + lo, hi - lo + 1, cmp);
            return;
        }
        depth--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽은 재귀, 큰 쪽은 반복 -> 스택 깊이 O(log N) */
        if (p - lo < hi - p) {
            introLoop(A, lo, p - 1, depth, cmp);
            lo = p + 1;
        } else {
            introLoop(A, p + 1, hi, depth, cmp);
            hi = p - 1;
        }
    }
    /* 길이 3 이하 마무리 */
    if (hi - lo + 1 == 3) {
        sort3(A, lo, lo + 1, hi, cmp);
    } else if (hi - lo + 1 == 2) {
        if (cmp(A[hi], A[lo]) < 0) swap(&A[lo], &A[hi]);
    }
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0;
    for (int m = n; m > 1; m >>= 1) lg++;      /* lg = floor(log2 n) */
    introLoop(A, 0, n - 1, 2 * lg, cmp);       /* 깊이 제한 2*floor(log2 n) */
}
```

## 왜 비교 횟수 4 × N log₂N 안에 들어가는가

N = 20,000이면 log₂N ≈ 14.29이고 기준은 4 × N log₂N ≈ 1,143,000회입니다.

- **퀵 정렬 부분의 상한**: 길이 m인 구간을 한 번 분할하는 데 드는 비교는 중앙값 고르기 3회를 포함해 대략 m + 2회입니다. 같은 깊이에 있는 구간들은 서로 겹치지 않으므로 한 깊이에서 쓰는 비교는 N + (그 깊이의 분할 수 × 2) 이하입니다. 깊이는 최대 28이므로 입력이 아무리 나빠도 퀵 정렬 부분은 약 28N + 2N = 30N, 즉 **60만 회 이하**입니다.
- **힙 정렬 부분**: 상향식 힙 정렬은 보통 N log₂N + O(N), 즉 약 30만 회 안팎입니다. 이론상 최악도 1.5 N log₂N(약 43만 회) 수준입니다.
- **맥길로이 적대 입력**: 이 경우가 가장 나쁩니다. 28단계 분할을 거의 다 쓰고(약 56만 회) 나머지 대부분을 힙 정렬(약 30만 회)로 처리하므로 대략 85만~90만 회 정도로 예상합니다. 위의 상한을 모두 더해도 110만 회 이하라서 기준 114만 회 안에 들어갑니다.
- **나머지 입력**: 무작위 순열, 정렬된 배열, 역순, 모든 값이 같은 배열은 분할이 고르게 되거나 거의 고르게 되므로 약 N log₂N ~ 1.2 N log₂N(30만~35만 회)입니다. 올라갔다 내려가는 배열이나 머서 킬러 수열은 분할이 쏠리더라도 깊이 제한 때문에 위 상한을 넘지 않습니다.

참고로 힙 정렬을 보통 방식(층마다 비교 2회)으로 쓰면 맥길로이 입력에서 56만 + 약 55만 ≈ 111만 회가 되어 기준에 아슬아슬하게 걸칩니다. 그래서 상향식 방식을 썼습니다.

위 숫자는 분석으로 추정한 값입니다. 실제 횟수는 아래 테스트 코드로 바로 확인해 볼 수 있습니다.

## 테스트 코드 (일곱 가지 입력)

위 인트로 정렬 코드를 같은 파일 위쪽에 두고 `gcc -O2 test.c -lm`으로 컴파일하면 됩니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ... 위의 introSort 코드 ... */

#define N 20000

static long long ncmp;

static int cmp_int(int a, int b) { ncmp++; return (a > b) - (a < b); }

/* 맥길로이 적대적 비교 함수 */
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

static int cmp_qsort(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static void testValues(const char* name, int A[], int n, double limit) {
    int* ref = malloc(n * sizeof *ref);
    memcpy(ref, A, n * sizeof *ref);
    qsort(ref, n, sizeof *ref, cmp_qsort);      /* 정답 */

    ncmp = 0;
    introSort(A, n, cmp_int);
    int ok = memcmp(A, ref, n * sizeof *ref) == 0;

    printf("%-14s cmp = %9lld  %-4s  %s\n", name, ncmp,
           ncmp <= limit ? "OK" : "OVER", ok ? "sorted" : "WRONG");
    free(ref);
}

static void testAdversary(int n, double limit) {
    int* A = malloc(n * sizeof *A);
    int* seen = calloc(n, sizeof *seen);
    val = malloc(n * sizeof *val);
    gas = n; nsolid = 0; candidate = 0;
    for (int i = 0; i < n; i++) { A[i] = i; val[i] = gas; }

    ncmp = 0;
    introSort(A, n, cmp_adv_counted);

    int ok = 1;
    for (int i = 0; i < n; i++)                 /* 순열이 유지됐는지 */
        if (A[i] < 0 || A[i] >= n || seen[A[i]]++) ok = 0;
    for (int i = 1; ok && i < n; i++)           /* 확정된 값 기준으로 정렬됐는지 */
        if (val[A[i - 1]] > val[A[i]]) ok = 0;

    printf("%-14s cmp = %9lld  %-4s  %s\n", "7. McIlroy", ncmp,
           ncmp <= limit ? "OK" : "OVER", ok ? "sorted" : "WRONG");
    free(A); free(seen); free(val);
}

int main(void) {
    static int A[N];
    double limit = 4.0 * N * log2((double)N);
    printf("limit = %.0f\n", limit);

    /* 1. 무작위 순열 */
    srand(12345);
    for (int i = 0; i < N; i++) A[i] = i + 1;
    for (int i = N - 1; i > 0; i--) {
        int r = (int)((((unsigned)rand() << 15) ^ (unsigned)rand()) % (unsigned)(i + 1));
        swap(&A[i], &A[r]);
    }
    testValues("1. random", A, N, limit);

    /* 2. 정렬된 배열 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    testValues("2. sorted", A, N, limit);

    /* 3. 역순 */
    for (int i = 0; i < N; i++) A[i] = N - i;
    testValues("3. reversed", A, N, limit);

    /* 4. 모든 값이 같음 */
    for (int i = 0; i < N; i++) A[i] = 7;
    testValues("4. all equal", A, N, limit);

    /* 5. 1, 2, ..., N/2, N/2, ..., 1 */
    for (int i = 0; i < N / 2; i++) { A[i] = i + 1; A[N - 1 - i] = i + 1; }
    testValues("5. organ pipe", A, N, limit);

    /* 6. 머서의 세 값 중앙값 킬러 수열 (N = 2k)
          앞 절반: i가 홀수면 i, 짝수면 k+i-1 / 뒤 절반: 2, 4, ..., 2k */
    {
        int k = N / 2;
        for (int i = 1; i <= k; i++) A[i - 1] = (i % 2) ? i : k + i - 1;
        for (int i = 1; i <= k; i++) A[k + i - 1] = 2 * i;
    }
    testValues("6. Musser", A, N, limit);

    /* 7. 맥길로이 적대적 비교 함수 */
    testAdversary(N, limit);

    return 0;
}
```

참고할 점이 하나 있습니다. 머서의 킬러 수열은 머서 논문에 나온 "첫 값, 가운데 값, 마지막 값의 중앙값 + 특정 분할 방식"을 겨냥해 만든 입력입니다. 그래서 분할 방식이 다른 이 구현에서는 원래만큼 치명적이지 않을 수 있습니다. 반면 맥길로이의 적대적 비교 함수는 어떤 퀵 정렬이든 비교하는 그 순간에 값을 정해 분할을 망가뜨리므로, 깊이 제한이 실제로 작동하는지 확인하기에 가장 좋은 입력입니다. 두 입력 모두 깊이 제한 덕분에 비교 횟수가 위에서 계산한 상한을 넘지 않습니다.
