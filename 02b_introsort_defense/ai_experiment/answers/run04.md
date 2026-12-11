원래 코드가 느려지는 원인은 두 가지입니다.

1. **재귀 깊이에 제한이 없습니다.** 세 값의 중앙값으로 피벗을 골라도 오르내리는 배열, 머서 킬러 수열, 맥길로이 적대적 비교 함수에서는 한 번 분할할 때마다 원소가 몇 개씩만 떨어져 나갑니다. 그래서 분할이 N번 가까이 이어지고 비교 횟수는 N²에 가까워집니다.
2. **로무토(Lomuto) 분할은 `cmp(A[j], pivot) < 0`일 때만 왼쪽으로 보냅니다.** 모든 값이 같은 배열에서는 피벗과 같은 원소가 전부 오른쪽에 남습니다. 그래서 한 번 분할할 때 한 개씩만 줄어듭니다.

깊이 제한만 넣어서 인트로 정렬로 바꾸면 1번은 해결됩니다. 하지만 그것만으로는 요구하신 상한을 맞추기 어렵습니다. 깊이 제한을 보통 쓰는 2⌊log₂N⌋ = 28로 잡으면, 최악의 입력에서는 힙 정렬로 넘어가기 전까지 비교만 대략 28 × 20,000 = 56만 회를 씁니다. 그 뒤 일반 힙 정렬은 최악에 약 2N log₂N ≈ 57만 회를 더 씁니다. 합치면 113만 회가 넘어서 한도인 약 114만 3천 회에 거의 닿거나 넘어갑니다. 그래서 아래 세 가지를 함께 고쳤습니다.

- **깊이 제한 2⌊log₂N⌋**를 넘으면 그 구간은 힙 정렬로 정렬합니다(인트로 정렬의 핵심입니다).
- **분할을 호어(Hoare) 방식으로 바꿨습니다.** 양쪽 포인터가 피벗과 **같은 값에서도 멈추게** 해서, 모든 값이 같은 배열이 가운데에서 반씩 나뉩니다. 이 경우는 N log₂N 수준으로 끝납니다.
- **힙 정렬은 상향식(bottom-up) 힙 정렬로 씁니다.** 루트에서 잎까지는 두 자식끼리만 비교해서 내려갑니다(한 층에 1회). 그다음 잎에서 위로 올라가며 내려보낼 원소가 들어갈 자리를 찾습니다. 평균 N log₂N + O(N), 최악 약 1.5N log₂N 회이므로, 일반 힙 정렬(약 2N log₂N)보다 확실히 적습니다.
- 원소 16개 이하인 작은 구간은 삽입 정렬로 마무리합니다.

원소끼리의 비교는 세 값의 중앙값, 분할, 삽입 정렬, 힙 정렬 어디서든 모두 `cmp`로만 합니다. 피벗은 값을 `int pivot`에 복사해서 넘기는데, 맥길로이 테스트에서는 배열에 원소 번호가 들어 있으므로 번호가 복사됩니다. 따라서 `cmp_adv`에도 그대로 맞습니다.

## 인트로 정렬 코드

```c
#include <stddef.h>

#define INSERTION_THRESHOLD 16

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* 작은 구간: 삽입 정렬 */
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

/* 상향식 sift-down: B[0..m-1]이 최대 힙, root 위치의 원소를 제자리로 내린다 */
static void siftDownBottomUp(int B[], int root, int m, int (*cmp)(int, int)) {
    int j = root;
    /* 1) 더 큰 자식을 따라 잎까지 내려간다 (한 층에 비교 1회) */
    while (2 * j + 2 < m)
        j = (cmp(B[2 * j + 1], B[2 * j + 2]) < 0) ? 2 * j + 2 : 2 * j + 1;
    if (2 * j + 1 < m)
        j = 2 * j + 1;
    /* 2) 잎에서 올라가며 B[root]가 들어갈 자리를 찾는다 */
    while (cmp(B[root], B[j]) > 0)
        j = (j - 1) / 2;
    /* 3) 경로 위의 원소를 한 칸씩 올리고 B[root]를 j에 넣는다 */
    int x = B[j];
    B[j] = B[root];
    while (j > root) {
        j = (j - 1) / 2;
        int t = B[j];
        B[j] = x;
        x = t;
    }
}

/* A[lo..hi]를 힙 정렬 */
static void heapSort(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* B = A + lo;
    int m = hi - lo + 1;
    for (int i = m / 2 - 1; i >= 0; i--)
        siftDownBottomUp(B, i, m, cmp);
    for (int end = m - 1; end > 0; end--) {
        swap(&B[0], &B[end]);
        siftDownBottomUp(B, 0, end, cmp);
    }
}

/* 세 값의 중앙값 + 호어식 분할 (같은 값에서도 멈춤). 구간 크기는 3 이상이어야 한다 */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi], A[lo]) < 0)  swap(&A[hi], &A[lo]);
    if (cmp(A[hi], A[mid]) < 0) swap(&A[hi], &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi]. 피벗을 hi-1로 옮긴다.
       A[lo]와 A[hi]는 양쪽 스캔의 보초(sentinel) 역할을 한다. */
    swap(&A[mid], &A[hi - 1]);
    int pivot = A[hi - 1];

    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) { }   /* 피벗 이상에서 멈춤 */
        while (cmp(pivot, A[--j]) < 0) { }   /* 피벗 이하에서 멈춤 */
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);                 /* 피벗을 최종 위치로 */
    return i;
}

static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > INSERTION_THRESHOLD) {
        if (depth == 0) {                    /* 재귀가 너무 깊다: 힙 정렬로 전환 */
            heapSort(A, lo, hi, cmp);
            return;
        }
        depth--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽은 재귀, 큰 쪽은 반복 → 호출 스택 깊이 O(log N) */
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

static int floorLog2(int n) {
    int k = 0;
    while (n > 1) { n >>= 1; k++; }
    return k;
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (A == NULL || n < 2) return;
    introLoop(A, 0, n - 1, 2 * floorLog2(n), cmp);
}
```

## 일곱 가지 입력 검사용 코드

위 코드 아래에 붙여서 `gcc -O2 intro.c -o intro -lm`으로 빌드하면 됩니다. 1~6번은 `qsort` 결과와 똑같은지 비교하고, 7번은 결과가 0 ~ N-1의 순열인지와 확정된 값 순서대로 놓였는지를 확인합니다. 각 입력마다 `cmp` 호출 횟수와 한도(4N log₂N)를 함께 출력합니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static long long ncmp;

static int cmp_int(int a, int b) { ncmp++; return (a > b) - (a < b); }

/* 맥길로이 적대적 비교 함수 (질문에 주신 그대로) */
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

static int cmp_ref(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static unsigned int rng_state = 2463534242u;
static unsigned int xorshift32(void) {
    unsigned int x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng_state = x;
}

static void make_input(int kind, int A[], int n) {
    switch (kind) {
    case 0: /* 무작위 순열 */
        for (int i = 0; i < n; i++) A[i] = i + 1;
        for (int i = n - 1; i > 0; i--) {
            int j = (int)(xorshift32() % (unsigned int)(i + 1));
            swap(&A[i], &A[j]);
        }
        break;
    case 1: /* 정렬된 배열 */
        for (int i = 0; i < n; i++) A[i] = i + 1;
        break;
    case 2: /* 역순 */
        for (int i = 0; i < n; i++) A[i] = n - i;
        break;
    case 3: /* 모두 같은 값 */
        for (int i = 0; i < n; i++) A[i] = 7;
        break;
    case 4: { /* 1, 2, ..., N/2, N/2, ..., 1 */
        int h = n / 2;
        for (int i = 0; i < h; i++) A[i] = i + 1;
        for (int i = 0; i < n - h; i++) A[h + i] = h - i;
        break;
    }
    case 5: { /* 머서의 median-of-3 킬러 수열 (1-기반 정의를 0-기반으로 옮김) */
        int k = n / 2;
        for (int i = 1; i <= k; i++) {
            A[i - 1] = (i % 2 == 1) ? i : k + i - 1;
            A[k + i - 1] = 2 * i;
        }
        if (n % 2 == 1) A[n - 1] = n;
        break;
    }
    }
}

static void report(const char* name, long long cnt, double limit, int ok) {
    printf("%-28s cmp = %9lld  (limit %9.0f, %5.1f%%)  %s  %s\n",
           name, cnt, limit, 100.0 * (double)cnt / limit,
           cnt <= (long long)limit ? "OK  " : "OVER",
           ok ? "sorted" : "WRONG");
}

int main(void) {
    const int N = 20000;
    const double limit = 4.0 * N * log2((double)N);
    const char* names[6] = {
        "1. random permutation", "2. sorted", "3. reversed",
        "4. all equal", "5. up then down (organ pipe)", "6. Musser killer"
    };
    int* A = malloc(sizeof(int) * N);
    int* ref = malloc(sizeof(int) * N);
    if (!A || !ref) return 1;

    for (int t = 0; t < 6; t++) {
        make_input(t, A, N);
        memcpy(ref, A, sizeof(int) * N);
        qsort(ref, N, sizeof(int), cmp_ref);
        ncmp = 0;
        introSort(A, N, cmp_int);
        int ok = memcmp(A, ref, sizeof(int) * N) == 0;
        report(names[t], ncmp, limit, ok);
    }

    /* 7. 맥길로이 적대적 비교 함수 */
    val = malloc(sizeof(int) * N);
    char* seen = calloc(N, 1);
    if (!val || !seen) return 1;
    gas = N; nsolid = 0; candidate = 0;
    for (int i = 0; i < N; i++) { val[i] = gas; A[i] = i; }
    ncmp = 0;
    introSort(A, N, cmp_adv_counted);
    int ok = 1;
    for (int i = 0; i < N; i++) {
        if (A[i] < 0 || A[i] >= N || seen[A[i]]) { ok = 0; break; }
        seen[A[i]] = 1;
        if (i > 0 && val[A[i - 1]] > val[A[i]]) { ok = 0; break; }
    }
    report("7. McIlroy adversary", ncmp, limit, ok);

    free(seen); free(val); free(ref); free(A);
    return 0;
}
```

## 비교 횟수가 한도 안에 드는 이유

아래 숫자는 제가 실제로 실행해서 얻은 값이 아니고 계산으로 잡은 예상치입니다. 정확한 값은 위 검사 코드를 돌려서 확인해 주세요. N = 20,000이면 N log₂N ≈ 285,754이고 한도는 약 1,143,017회입니다.

- **무작위, 정렬, 역순, 모두 같은 값**: 정렬된 배열과 역순 배열은 세 값의 중앙값이 정확히 가운데 값을 골라서 거의 반씩 나뉩니다. 모두 같은 값은 호어식 분할이 같은 값에서도 멈추므로 역시 반씩 나뉩니다. 무작위 순열은 세 값의 중앙값 퀵 정렬의 평균인 약 1.2N log₂N 정도가 됩니다. 어느 쪽이든 한도의 3분의 1 안팎으로 예상합니다.
- **오르내리는 배열, 머서 킬러 수열, 맥길로이 적대적 비교 함수**: 최악의 경우를 따져 보면 다음과 같습니다.
  - 분할 단계: 깊이가 28을 넘지 않으므로, 깊이마다 분할하는 구간 길이의 합이 N 이하입니다. 그래서 대략 28N ≈ 56만 회 이하입니다.
  - 힙 정렬 단계: 남은 원소 전체를 상향식 힙 정렬로 처리해도 힙 만들기 약 2N(4만 회)에 정렬 단계 최악 약 1.5N log₂N(약 43만 회)입니다.
  - 합치면 많아야 약 103만 회로, 한도인 114만 회 아래입니다. 실제로는 상향식 힙 정렬이 대개 N log₂N 근처에서 끝나므로 90만 회 안팎으로 예상합니다.

깊이 제한만 넣고 로무토 분할과 일반 힙 정렬을 그대로 두면, 같은 계산으로 최악의 경우 113만 ~ 117만 회가 나옵니다. 한도를 넘을 수 있는 구간이라서 분할과 힙 정렬도 함께 바꿨습니다.
