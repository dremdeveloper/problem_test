원래 코드가 느려지는 이유를 먼저 짚고, 고친 코드와 7가지 입력을 확인하는 테스트 코드를 함께 드리겠습니다.

## 원래 코드가 N²이 되는 이유

1. **같은 값이 많을 때(4번 입력)**
   `partition`은 로무토 방식이고 `cmp(A[j], pivot) < 0`인 원소만 왼쪽으로 보냅니다. 모든 값이 같으면 피벗보다 작은 원소가 하나도 없으니 매번 `[0개 | 피벗 | n-1개]`로 나뉩니다. 세 값의 중앙값을 써도 소용이 없고, 비교 횟수가 N²/2(약 2억 회)가 됩니다.
2. **세 값의 중앙값을 노린 입력(6, 7번)**
   머서의 킬러 수열과 맥길로이의 적대적 비교 함수는 고른 피벗이 늘 구간에서 거의 가장 작은 값이 되게 만듭니다. 그러면 매번 원소가 한두 개만 떨어져 나가고, 재귀 깊이가 N에 가까워집니다.

그래서 두 가지를 고쳐야 합니다.

- **분할 방식**: 피벗과 같은 값에서도 멈추는 호어(Hoare)식 양방향 분할로 바꿉니다. 같은 값들이 양쪽으로 고르게 나뉘므로 4번 입력도 N log N이 됩니다.
- **깊이 한도**: 재귀가 한도를 넘으면 그 구간을 힙 정렬로 넘깁니다(인트로 정렬). 6, 7번처럼 일부러 나쁜 피벗을 만드는 입력은 이걸로 막습니다.

## 깊이 한도를 1.5⌊log₂N⌋로 둔 이유

머서의 원래 논문은 한도를 2⌊log₂N⌋로 둡니다. 그런데 이 문제는 비교 횟수 상한이 4·N·log₂N ≈ **1,143,017회**로 정해져 있어서 그대로 쓰면 여유가 거의 없습니다. N = 20,000으로 최악의 경우를 계산해 보면 다음과 같습니다.

- **퀵 정렬 단계**: 분할 한 번의 비용은 구간 크기 m에 2~3회를 더한 정도입니다(중앙값 고르기 3회 포함). 적대적 입력에서는 한 단계마다 원소가 거의 줄지 않으므로 "한도 × N"만큼 비교합니다.
- **힙 정렬 단계**: 표준 힙 정렬은 한 번 내려갈 때 층마다 최대 2회 비교합니다. 원소 2만 개 전체를 힙 정렬하면 정렬 단계에서 최대 약 49만 회, 힙을 만드는 단계에서 약 4만 회로, 합쳐서 **최대 약 54만 회**입니다.

| 깊이 한도 | 퀵 정렬 단계(최악) | 힙 정렬 단계(최악) | 합계 | 상한 114.3만 대비 |
|---|---|---|---|---|
| 2⌊log₂N⌋ = 28 | 약 56만 | 약 54만 | 약 110만 | 여유 4% 정도라 위험 |
| 1.5⌊log₂N⌋ = 21 | 약 42만 (부가 비용을 넉넉히 잡아도 46만) | 약 54만 | **약 100만 이하** | 여유 있음 |

한도를 21까지만 낮춘 데에도 이유가 있습니다. 더 낮추면(예: ⌊log₂N⌋ = 14) 무작위 입력에서도 한도에 걸리는 구간이 자주 생깁니다. 중앙값 피벗 퀵 정렬도 평균 재귀 깊이가 이 정도는 되기 때문입니다. 그러면 평범한 입력에서 힙 정렬이 자주 돌아 느려집니다.

크기 16 이하의 작은 구간은 삽입 정렬로 처리합니다. 삽입 정렬로 가는 원소와 힙 정렬로 가는 원소는 겹치지 않습니다. 또 삽입 정렬 비용은 원소 하나당 많아야 7.5회로 힙 정렬보다 작으므로 위 합계를 넘기지 않습니다.

## 인트로 정렬 코드

```c
#include <stddef.h>

#define CUTOFF 16   /* 이 크기 이하 구간은 삽입 정렬 */

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* ---------- 삽입 정렬: A[left..right] ---------- */
static void insertionSort(int A[], int left, int right, int (*cmp)(int, int)) {
    for (int i = left + 1; i <= right; i++) {
        int key = A[i];
        int j = i - 1;
        while (j >= left && cmp(A[j], key) > 0) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = key;
    }
}

/* ---------- 힙 정렬: H[0..n-1], 최대 힙 ---------- */
static void siftDown(int H[], int root, int size, int (*cmp)(int, int)) {
    int x = H[root];
    for (;;) {
        int child = 2 * root + 1;
        if (child >= size) break;
        if (child + 1 < size && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(x, H[child]) >= 0) break;   /* x가 더 크거나 같으면 자리 확정 */
        H[root] = H[child];
        root = child;
    }
    H[root] = x;
}

static void heapSort(int H[], int n, int (*cmp)(int, int)) {
    for (int i = n / 2 - 1; i >= 0; i--) siftDown(H, i, n, cmp);
    for (int end = n - 1; end > 0; end--) {
        swap(&H[0], &H[end]);
        siftDown(H, 0, end, cmp);
    }
}

/* ---------- 인트로 정렬 본체: A[left..right] ---------- */
static void introLoop(int A[], int left, int right, int depth, int (*cmp)(int, int)) {
    while (right - left + 1 > CUTOFF) {
        if (depth == 0) {                       /* 재귀가 너무 깊음: 힙 정렬로 전환 */
            heapSort(A + left, right - left + 1, cmp);
            return;
        }
        depth--;

        /* 세 값의 중앙값: A[left] <= A[mid] <= A[right]로 맞춤 */
        int mid = left + (right - left) / 2;
        if (cmp(A[mid], A[left]) < 0)   swap(&A[mid], &A[left]);
        if (cmp(A[right], A[left]) < 0) swap(&A[right], &A[left]);
        if (cmp(A[right], A[mid]) < 0)  swap(&A[right], &A[mid]);

        /* 피벗을 right-1로 옮김. A[left]와 A[right-1]이 양쪽 보초 역할 */
        swap(&A[mid], &A[right - 1]);
        int pivot = A[right - 1];

        /* 호어식 분할: 피벗과 같은 값에서도 멈추므로 같은 값이 양쪽으로 고르게 나뉨 */
        int i = left, j = right - 1;
        for (;;) {
            while (cmp(A[++i], pivot) < 0) { }  /* 늦어도 right-1(피벗)에서 멈춤 */
            while (cmp(pivot, A[--j]) < 0) { }  /* 늦어도 left에서 멈춤 */
            if (i >= j) break;
            swap(&A[i], &A[j]);
        }
        swap(&A[i], &A[right - 1]);             /* 피벗을 최종 자리 i로 */

        /* 작은 쪽은 재귀, 큰 쪽은 반복: 호출 스택 깊이 O(log N) */
        if (i - left < right - i) {
            introLoop(A, left, i - 1, depth, cmp);
            left = i + 1;
        } else {
            introLoop(A, i + 1, right, depth, cmp);
            right = i - 1;
        }
    }
    insertionSort(A, left, right, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (A == NULL || n < 2) return;
    int lg = 0;
    for (int m = n; m > 1; m >>= 1) lg++;      /* lg = floor(log2 n) */
    int depthLimit = lg + lg / 2;              /* 1.5 * floor(log2 n), N=20000이면 21 */
    introLoop(A, 0, n - 1, depthLimit, cmp);
}
```

원소끼리의 비교는 중앙값 고르기, 분할, 삽입 정렬, 힙 정렬 모두 `cmp`만 씁니다. 값을 직접 비교하는 곳은 없습니다. 맥길로이 적대적 비교 함수처럼 배열에 원소 번호를 넣고 값을 비교 시점에 정하는 경우에도 그대로 동작합니다. `pivot` 변수에 원소 번호를 담아 `cmp`에 넘기기 때문입니다.

## 7가지 입력 확인용 테스트 코드

위 코드 아래에 이어 붙여 한 파일로 컴파일하면 됩니다. `cmp_adv`는 주신 코드에 횟수 세는 줄 하나만 더했습니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#define N 20000

static long ncmp;

static int cmp_int(int a, int b) { ncmp++; return (a > b) - (a < b); }

static int cmp_qsort(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

/* 맥길로이 적대적 비교 함수 (횟수 세기만 추가) */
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

static uint32_t rng = 2463534242u;
static uint32_t xorshift32(void) {
    uint32_t x = rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng = x;
}

/* 머서의 세 값 중앙값 킬러 수열 (n = 2k, k 짝수)
   1, k+1, 3, k+3, ..., k-1, 2k-1, 2, 4, 6, ..., 2k */
static void musserKiller(int A[], int n) {
    int k = n / 2;
    for (int i = 1; i <= k; i++) {
        if (i % 2 == 1) { A[i - 1] = i; A[i] = k + i; }
        A[k + i - 1] = 2 * i;
    }
}

static long limit;

static void testValues(const char* name, const int* src, int n) {
    int* A = malloc(n * sizeof(int));
    int* B = malloc(n * sizeof(int));
    memcpy(A, src, n * sizeof(int));
    memcpy(B, src, n * sizeof(int));
    qsort(B, n, sizeof(int), cmp_qsort);        /* 정답 */

    ncmp = 0;
    introSort(A, n, cmp_int);
    int ok = memcmp(A, B, n * sizeof(int)) == 0;
    printf("%-20s cmp = %8ld  %-4s  %s\n", name, ncmp,
           ncmp <= limit ? "OK" : "OVER", ok ? "정렬 정확" : "정렬 틀림");
    free(A); free(B);
}

static void testAdversary(int n) {
    int* A = malloc(n * sizeof(int));
    int* seen = calloc(n, sizeof(int));
    val = malloc(n * sizeof(int));
    gas = n; nsolid = 0; candidate = 0;
    for (int i = 0; i < n; i++) { A[i] = i; val[i] = gas; }

    ncmp = 0;
    introSort(A, n, cmp_adv);

    int ok = 1;
    for (int i = 0; i < n; i++) {               /* 원소 번호가 하나씩 그대로 있는지 */
        if (A[i] < 0 || A[i] >= n || seen[A[i]]++) { ok = 0; break; }
    }
    for (int i = 1; ok && i < n; i++)           /* 확정된 값 기준으로 정렬됐는지 */
        if (val[A[i - 1]] > val[A[i]]) ok = 0;

    printf("%-20s cmp = %8ld  %-4s  %s\n", "7. McIlroy 적대", ncmp,
           ncmp <= limit ? "OK" : "OVER", ok ? "정렬 정확" : "정렬 틀림");
    free(A); free(seen); free(val);
}

int main(void) {
    static int src[N];
    limit = (long)(4.0 * N * log2((double)N));
    printf("상한 4 N log2 N = %ld\n\n", limit);

    for (int i = 0; i < N; i++) src[i] = i + 1;          /* 1. 무작위 순열 */
    for (int i = N - 1; i > 0; i--) {
        int j = (int)(xorshift32() % (uint32_t)(i + 1));
        int t = src[i]; src[i] = src[j]; src[j] = t;
    }
    testValues("1. 무작위 순열", src, N);

    for (int i = 0; i < N; i++) src[i] = i + 1;          /* 2. 정렬됨 */
    testValues("2. 이미 정렬됨", src, N);

    for (int i = 0; i < N; i++) src[i] = N - i;          /* 3. 역순 */
    testValues("3. 역순", src, N);

    for (int i = 0; i < N; i++) src[i] = 7;              /* 4. 모두 같은 값 */
    testValues("4. 모두 같은 값", src, N);

    for (int i = 0; i < N; i++)                          /* 5. 1..N/2, N/2..1 */
        src[i] = (i < N / 2) ? i + 1 : N - i;
    testValues("5. 올라갔다 내려감", src, N);

    musserKiller(src, N);                                /* 6. 머서 킬러 */
    testValues("6. Musser 킬러", src, N);

    testAdversary(N);                                    /* 7. 맥길로이 적대 */
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다(`log2` 때문에 `-lm`이 필요합니다).

```
gcc -O2 -std=c99 introsort.c -o introsort -lm
./introsort
```

## 예상 결과

저는 여기서 직접 실행해 보지 못했습니다. 아래 수치는 계산으로 잡은 범위이니 위 테스트로 꼭 확인해 주세요.

- **1~5번**: 분할이 고르게 되므로 대략 N log₂N(약 29만 회) 근처, 많아도 30만 회대에서 끝날 것으로 봅니다. 4번(모두 같은 값)은 원래 코드에서 약 2억 회였지만, 호어식 분할 덕분에 20만 회대로 줄어듭니다.
- **6, 7번**: 깊이 한도 21에 걸려 힙 정렬로 넘어갑니다. 퀵 정렬 단계 약 42만 회와 힙 정렬 단계 최대 약 54만 회를 더해도 **100만 회를 넘지 않습니다**. 특히 7번은 어떤 정렬 알고리즘이든 최대한 괴롭히도록 만든 비교 함수입니다. 그래서 이 입력에서 나오는 값이 사실상 이 코드의 최악에 가깝습니다.

혹시 7번이 생각보다 상한에 가깝게 나오면 `depthLimit`을 `lg + lg / 4`처럼 조금 더 낮추면 됩니다. 반대로 1번 무작위 입력의 횟수가 눈에 띄게 늘어나면 한도가 너무 낮다는 뜻이니 그 사이에서 맞추면 됩니다.
