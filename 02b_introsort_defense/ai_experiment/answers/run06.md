원래 코드가 N²까지 느려지는 이유는 두 가지입니다.

1. **분할이 같은 값을 한쪽으로만 몰아넣습니다.** Lomuto 분할에서 `cmp(A[j], pivot) < 0`일 때만 왼쪽으로 보내기 때문에 피벗과 같은 값은 모두 오른쪽에 남습니다. 모든 값이 같은 배열이면 매번 `p = left`가 되어 구간이 한 칸씩만 줄어듭니다. 이렇게 되면 N²/2번, 약 2억 번을 비교합니다.
2. **세 값의 중앙값으로도 나쁜 피벗을 피할 수 없습니다.** 머서의 킬러 수열이나 맥길로이의 적대적 비교 함수를 쓰면 매번 거의 가장 작은 값이 피벗으로 뽑히게 됩니다.

그래서 아래처럼 고쳤습니다.

- **깊이 제한**: 재귀 깊이가 2⌊log₂N⌋를 넘으면 그 구간은 힙 정렬로 넘깁니다. N = 20,000이면 28입니다.
- **분할 방식 변경 (Lomuto → Hoare)**: 왼쪽과 오른쪽 포인터가 피벗과 **같은 값에서도 멈추고** 서로 바꿉니다. 이렇게 하면 모든 값이 같아도 배열이 반씩 나뉩니다. 세 값을 정렬해 두면 `A[lo] ≤ 피벗 ≤ A[hi]`가 되므로 두 값이 보초 역할을 해서 범위를 따로 검사할 필요가 없습니다.
- **힙 정렬은 bottom-up 방식**: 비교 예산이 생각보다 빠듯해서 이 방식을 골랐습니다. 적대적 입력에서는 퀵 정렬 단계가 깊이 제한까지 거의 N개씩 28번 분할하므로 이것만으로 약 56만 번을 씁니다. 여기에 교과서식 힙 정렬(한 층 내려갈 때마다 비교 2번)을 붙이면 약 53만 번이 더해져 109만 번 정도가 되고, 한도인 114만 번에 너무 가깝습니다. bottom-up 힙 정렬은 큰 자식을 따라 잎까지 한 층에 비교 1번으로 내려간 다음, 들어갈 자리를 위로 거슬러 찾습니다. 그래서 정렬 단계 비교가 대략 N log₂N(약 25만 번)에 조금 더한 정도로 줄어듭니다.
- **작은 구간은 삽입 정렬**: 원소가 16개 이하인 구간은 삽입 정렬로 처리합니다.
- **스택 깊이 제한**: 작은 쪽만 재귀로 부르고 큰 쪽은 반복문으로 처리해서 스택 깊이를 O(log N)으로 묶었습니다.

원소끼리의 비교는 힙 정렬과 삽입 정렬까지 모두 `cmp`로만 합니다. 피벗은 원소 자체(맥길로이 테스트에서는 원소 번호)를 복사해 두고 `cmp`에 넘기기만 하므로, 적대적 비교 함수와 함께 써도 문제가 없습니다.

## 인트로 정렬 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

#define INSERTION_THRESHOLD 16

/* ---------- 삽입 정렬: A[lo..hi] ---------- */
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

/* ---------- bottom-up 힙 정렬 ---------- */
/* a[0..n-1]에서 a[root]를 알맞은 자리까지 내린다 (최대 힙) */
static void siftDown(int a[], int root, int n, int (*cmp)(int, int)) {
    int x = a[root];
    int j = root;

    /* 1단계: 큰 자식 쪽으로 잎까지 내려간다 (층마다 비교 1번) */
    for (;;) {
        int c = 2 * j + 1;
        if (c >= n) break;
        if (c + 1 < n && cmp(a[c], a[c + 1]) < 0) c++;
        j = c;
    }

    /* 2단계: 잎에서 위로 올라가며 x 이상인 첫 자리를 찾는다 */
    while (j > root && cmp(x, a[j]) > 0)
        j = (j - 1) / 2;

    /* 3단계: root ~ j 경로의 값을 한 칸씩 위로 올리고 x를 j에 놓는다 */
    int carry = x;
    while (j > root) {
        int t = a[j];
        a[j] = carry;
        carry = t;
        j = (j - 1) / 2;
    }
    a[root] = carry;
}

static void heapSortRange(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* a = A + lo;
    int n = hi - lo + 1;
    for (int i = n / 2 - 1; i >= 0; i--)
        siftDown(a, i, n, cmp);
    for (int end = n - 1; end > 0; end--) {
        swap(&a[0], &a[end]);
        siftDown(a, 0, end, cmp);
    }
}

/* ---------- 세 값의 중앙값 + Hoare 분할 ---------- */
/* 원소가 3개 이상인 구간에서만 부른다. 피벗의 최종 위치를 돌려준다. */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi], A[lo]) < 0)  swap(&A[hi], &A[lo]);
    if (cmp(A[hi], A[mid]) < 0) swap(&A[hi], &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi] */

    swap(&A[mid], &A[hi - 1]);      /* 피벗을 hi-1에 둔다 */
    int pivot = A[hi - 1];

    int i = lo, j = hi - 1;
    for (;;) {
        do i++; while (cmp(A[i], pivot) < 0);   /* A[hi-1](피벗)에서 반드시 멈춤 */
        do j--; while (cmp(pivot, A[j]) < 0);   /* A[lo](<= 피벗)에서 반드시 멈춤 */
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);        /* 피벗을 제자리로 */
    return i;
}

/* ---------- 인트로 정렬 본체 ---------- */
static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > INSERTION_THRESHOLD) {
        if (depth == 0) {               /* 너무 깊어졌으면 이 구간은 힙 정렬 */
            heapSortRange(A, lo, hi, cmp);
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
    insertionSort(A, lo, hi, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0;
    for (int m = n; m > 1; m >>= 1) lg++;   /* floor(log2 n) */
    introLoop(A, 0, n - 1, 2 * lg, cmp);
}
```

## 일곱 가지 입력 테스트 코드

`cmp` 호출 횟수를 세고, 결과가 맞는지와 4 × N log₂N 이하인지를 함께 확인합니다. 위 코드 바로 아래에 붙여서 `gcc -O2 intro.c -o intro -lm`으로 컴파일하면 됩니다.

```c
/* ---------- 테스트 ---------- */
static long long ncmp;

static int cmp_int(int a, int b) {
    ncmp++;
    return (a > b) - (a < b);
}

/* 맥길로이 적대적 비교 함수 (호출 횟수 세기만 추가) */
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

static int qcmp(const void* p, const void* q) {
    int a = *(const int*)p, b = *(const int*)q;
    return (a > b) - (a < b);
}

static unsigned int rng = 12345u;
static unsigned int xorshift(void) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

/* 머서의 세 값의 중앙값 킬러 수열 (n은 짝수) */
static void musserKiller(int a[], int n) {
    int k = n / 2;
    for (int i = 1; i <= k; i++) {
        if (i % 2 == 1) { a[i - 1] = i; a[i] = k + i; }
        a[k + i - 1] = 2 * i;
    }
}

static void runTest(const char* name, int A[], int n, double limit) {
    int* ref = malloc(n * sizeof(int));
    memcpy(ref, A, n * sizeof(int));
    qsort(ref, n, sizeof(int), qcmp);           /* 정답 (횟수에 안 셈) */

    ncmp = 0;
    introSort(A, n, cmp_int);
    int ok = memcmp(A, ref, n * sizeof(int)) == 0;

    printf("%-24s cmp = %9lld  %-5s  %s\n", name, ncmp,
           ncmp <= limit ? "OK" : "OVER", ok ? "정렬 맞음" : "정렬 틀림");
    free(ref);
}

int main(void) {
    const int N = 20000;
    double limit = 4.0 * N * log2((double)N);
    int* A = malloc(N * sizeof(int));
    printf("N = %d, 한도 4 N log2 N = %.0f\n\n", N, limit);

    /* 1. 무작위 순열 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    for (int i = N - 1; i > 0; i--) {
        int j = xorshift() % (i + 1);
        swap(&A[i], &A[j]);
    }
    runTest("1. random", A, N, limit);

    /* 2. 이미 정렬 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    runTest("2. sorted", A, N, limit);

    /* 3. 역순 */
    for (int i = 0; i < N; i++) A[i] = N - i;
    runTest("3. reversed", A, N, limit);

    /* 4. 모두 같은 값 */
    for (int i = 0; i < N; i++) A[i] = 7;
    runTest("4. all equal", A, N, limit);

    /* 5. 1, 2, ..., N/2, N/2, ..., 1 */
    for (int i = 0; i < N / 2; i++) A[i] = i + 1;
    for (int i = N / 2; i < N; i++) A[i] = N - i;
    runTest("5. organ pipe", A, N, limit);

    /* 6. 머서 킬러 수열 */
    musserKiller(A, N);
    runTest("6. Musser killer", A, N, limit);

    /* 7. 맥길로이 적대적 비교 함수 */
    val = malloc(N * sizeof(int));
    gas = N; nsolid = 0; candidate = 0;
    for (int i = 0; i < N; i++) { val[i] = gas; A[i] = i; }
    ncmp = 0;
    introSort(A, N, cmp_adv);
    {
        /* 원소 번호 0..N-1이 한 번씩 있는지, 확정된 값 순서대로인지 확인 */
        char* seen = calloc(N, 1);
        int ok = 1;
        for (int i = 0; i < N; i++) {
            if (A[i] < 0 || A[i] >= N || seen[A[i]]) { ok = 0; break; }
            seen[A[i]] = 1;
            if (i > 0 && val[A[i - 1]] > val[A[i]]) { ok = 0; break; }
        }
        printf("%-24s cmp = %9lld  %-5s  %s\n", "7. McIlroy adversary", ncmp,
               ncmp <= limit ? "OK" : "OVER", ok ? "정렬 맞음" : "정렬 틀림");
        free(seen);
    }

    free(val);
    free(A);
    return 0;
}
```

맥길로이 테스트에서는 정렬이 끝났을 때 값이 정해지지 않은(gas) 원소가 하나 남을 수 있습니다. 올바른 정렬이라면 최종 순서에서 이웃한 두 원소는 반드시 한 번 이상 직접 비교됩니다. 그때 둘 다 gas였다면 둘 중 하나의 값이 정해지므로, 끝까지 gas로 남는 원소는 많아야 하나이고 그 원소는 맨 끝(가장 큰 값 N)에 옵니다. 그래서 `val[A[i-1]] <= val[A[i]]`만 확인하면 됩니다. 검사할 때 `cmp_adv`를 다시 부르지 않고 `val` 배열을 직접 읽는 것도 같은 이유입니다.

## 예상 비교 횟수 (한도 약 114.3만 회)

직접 실행한 결과가 아니라 계산으로 짐작한 값이니, 위 테스트 코드로 꼭 확인해 주세요.

| 입력 | 예상 cmp 호출 횟수 | 근거 |
|---|---|---|
| 1. 무작위 | 약 30만 회 안팎 | 세 값의 중앙값 퀵 정렬 평균은 약 1.19 N log₂N |
| 2. 정렬됨 / 3. 역순 | 약 25만 ~ 30만 회 | 세 값의 중앙값이 정확히 가운데 값을 골라 반씩 나뉨 |
| 4. 모두 같은 값 | 약 28만 회 | Hoare 분할이 같은 값에서 멈춰 반씩 나뉨 |
| 5. 오르내림 | 약 30만 회 안팎 | 대부분 고르게 나뉨 |
| 6. 머서 킬러 | 많아야 80만 ~ 90만 회 | 이 분할 방식에서는 킬러가 덜 먹힐 수 있음 (가장 나빠도 7번과 같은 상한) |
| 7. 맥길로이 | 약 80만 ~ 90만 회 | 분할 28번 × 약 2만 = 약 56만 + bottom-up 힙 정렬 약 25만 ~ 30만 |

7번에서는 적대적 비교 함수가 피벗을 거의 항상 가장 작은 값으로 만들기 때문에, 깊이 28까지는 분할할 때마다 원소가 몇 개씩만 줄어들고 그 뒤 거의 N개 전체가 힙 정렬로 넘어갑니다. 위 표에서 가장 빠듯한 경우가 이것이라서 힙 정렬을 bottom-up 방식으로 골랐습니다. 교과서식 힙 정렬을 쓰면 109만 회 안팎까지 올라가서, 한도는 넘지 않더라도 여유가 거의 없습니다.

참고로 머서의 킬러 수열은 "첫 값, 가운데 값, 마지막 값의 중앙값을 고르고 피벗을 특정 위치로 옮기는" 원래 구현에 맞춰 만든 수열입니다. 위 코드처럼 피벗을 `hi-1`로 옮기는 Sedgewick식 분할에서는 원래만큼 나쁘게 동작하지 않을 수 있습니다. 어느 경우든 깊이 제한이 있으므로 최악이라도 7번과 같은 상한 안에 들어옵니다.
