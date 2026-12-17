## 원래 코드가 느려지는 이유

지금 코드에는 문제가 세 가지 있습니다.

1. **재귀 깊이에 제한이 없습니다.** 머서 킬러 수열이나 맥길로이 비교 함수처럼 세 값의 중앙값 피벗을 노리는 입력에서는 분할할 때마다 원소가 한두 개씩만 떨어져 나갑니다. 그러면 단계마다 남은 원소 거의 전부와 비교해야 하므로 비교 횟수가 N²/2(N = 20,000이면 약 2억 회)에 가까워집니다.
2. **같은 값에 약한 분할(Lomuto, `cmp < 0`)을 씁니다.** 모든 값이 같으면 `cmp(A[j], pivot) < 0`이 한 번도 참이 되지 않습니다. 그래서 피벗이 항상 맨 왼쪽에 놓이고, 한 번 분할할 때마다 원소가 딱 하나씩만 빠집니다. 깊이 제한만 추가해도 결과는 맞지만, 힙 정렬로 넘어가기 전까지 쓸데없는 비교가 수십만 번 쌓입니다.
3. **양쪽을 모두 재귀로 부릅니다.** 분할이 한쪽으로 쏠리면 호출 스택이 N 단계까지 깊어질 수 있습니다.

그래서 다음과 같이 고쳤습니다.

- **깊이 제한 2⌊log₂N⌋**: N = 20,000이면 28입니다. 이 깊이를 넘긴 구간은 힙 정렬로 마무리합니다.
- **Hoare 방식 분할(Sedgewick 스타일)**: 왼쪽, 오른쪽 탐색 모두 피벗과 **같은 값에서도 멈추고 교환**합니다. 모든 값이 같은 배열이 정확히 반으로 나뉩니다. 세 값의 중앙값 정렬 결과를 양 끝의 보초로 쓰므로 탐색할 때 범위 검사가 필요 없습니다.
- **상향식(bottom-up) 힙 정렬**: 일반 힙 정렬은 한 층 내려갈 때마다 비교를 2번 합니다(두 자식끼리 한 번, 더 큰 자식과 내려보낼 값 한 번). 그래서 약 2N log₂N, 즉 57만 회 정도가 듭니다. 상향식 힙 정렬은 먼저 더 큰 자식만 따라 잎까지 내려가고(층마다 1번), 거기서부터 거꾸로 올라오며 자리를 찾습니다. 이렇게 하면 약 N log₂N + O(N), 즉 30만 회대로 줄어듭니다. 이 차이가 이번 요구 사항에서 가장 중요합니다. 이유는 아래 "비교 횟수 계산"에 적었습니다.
- **작은 쪽만 재귀, 큰 쪽은 반복문**: 스택 깊이를 log₂N 이하로 묶어 둡니다.
- **16개 이하 구간은 삽입 정렬**로 처리합니다.

원소끼리의 비교는 중앙값 선택, 분할, 힙 정렬, 삽입 정렬 모두 `cmp`로만 합니다.

## 코드

인트로 정렬 본체와, 일곱 가지 입력으로 비교 횟수와 정렬 결과를 확인하는 `main`을 함께 넣었습니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =========================== 인트로 정렬 =========================== */

#define CUTOFF 16   /* 이 크기 이하 구간은 삽입 정렬 */

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* A[lo..hi] 삽입 정렬 */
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
 * 상향식 sift-down (B[0..m-1]은 최대 힙, root의 두 서브트리는 이미 힙)
 * 1) 더 큰 자식만 따라 잎까지 내려간다 (층마다 비교 1번)
 * 2) 잎에서 위로 올라오며 B[root]에 있던 값 x가 들어갈 자리를 찾는다
 * 3) 경로의 값들을 한 층씩 위로 올리고 x를 그 자리에 넣는다
 */
static void siftDownBottomUp(int B[], int root, int m, int (*cmp)(int, int)) {
    int x = B[root];
    int j = root;

    /* 1) 잎까지 내려가기 */
    while (2 * j + 2 < m) {                 /* 자식이 둘 */
        int c = 2 * j + 1;
        if (cmp(B[c + 1], B[c]) > 0) c++;
        j = c;
    }
    if (2 * j + 1 < m) j = 2 * j + 1;       /* 자식이 하나뿐이면 비교 없이 내려감 */

    /* 2) 위로 올라오며 x 이상인 첫 노드 찾기 (root 자신은 x이므로 비교하지 않음) */
    while (j > root && cmp(B[j], x) < 0) j = (j - 1) / 2;

    /* 3) j에 x를 넣고, j에서 root까지의 값을 한 층씩 위로 올린다 */
    int carry = B[j];
    B[j] = x;
    while (j > root) {
        j = (j - 1) / 2;
        int t = B[j];
        B[j] = carry;
        carry = t;
    }
}

/* A[lo..hi] 힙 정렬 */
static void heapSortRange(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* B = A + lo;
    int m = hi - lo + 1;
    for (int i = m / 2 - 1; i >= 0; i--)
        siftDownBottomUp(B, i, m, cmp);
    for (int end = m - 1; end > 0; end--) {
        swap(&B[0], &B[end]);
        siftDownBottomUp(B, 0, end, cmp);
    }
}

/*
 * 세 값의 중앙값 + Hoare 방식 분할 (원소 3개 이상일 때만 호출)
 * 피벗의 최종 위치를 돌려준다.
 */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi], A[lo]) < 0)  swap(&A[hi], &A[lo]);
    if (cmp(A[hi], A[mid]) < 0) swap(&A[hi], &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi]
       A[lo]는 오른쪽 탐색의 보초, 피벗을 둘 A[hi-1]은 왼쪽 탐색의 보초가 된다 */
    swap(&A[mid], &A[hi - 1]);
    int pivot = A[hi - 1];

    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) { }  /* 피벗 이상에서 멈춤 (같은 값에서도 멈춤) */
        while (cmp(pivot, A[--j]) < 0) { }  /* 피벗 이하에서 멈춤 (같은 값에서도 멈춤) */
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);                /* 피벗을 제자리에 */
    return i;
}

static void introLoop(int A[], int lo, int hi, int depthLimit, int (*cmp)(int, int)) {
    while (hi - lo + 1 > CUTOFF) {
        if (depthLimit == 0) {              /* 너무 깊어졌으면 힙 정렬로 마무리 */
            heapSortRange(A, lo, hi, cmp);
            return;
        }
        depthLimit--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽만 재귀, 큰 쪽은 반복문으로 이어서 처리 */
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
    for (int m = n; m > 1; m >>= 1) depthLimit++;   /* floor(log2 n) */
    depthLimit *= 2;                                 /* 2 * floor(log2 n) */
    introLoop(A, 0, n - 1, depthLimit, cmp);
}

/* =========================== 테스트 =========================== */

#define N 20000

static long long ncmp;

static int cmp_int(int a, int b) { ncmp++; return (a > b) - (a < b); }

/* 맥길로이 적대적 비교 함수 (문제에 주신 코드 그대로) */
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

static unsigned int rng = 2463534242u;
static unsigned int xorshift32(void) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static int cmp_qsort(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static void makeInput(int kind, int A[]) {
    int i;
    switch (kind) {
    case 1: /* 무작위 순열 */
        for (i = 0; i < N; i++) A[i] = i + 1;
        for (i = N - 1; i > 0; i--) {
            int j = (int)(xorshift32() % (unsigned)(i + 1));
            swap(&A[i], &A[j]);
        }
        break;
    case 2: /* 정렬됨 */
        for (i = 0; i < N; i++) A[i] = i + 1;
        break;
    case 3: /* 역순 */
        for (i = 0; i < N; i++) A[i] = N - i;
        break;
    case 4: /* 모두 같음 */
        for (i = 0; i < N; i++) A[i] = 7;
        break;
    case 5: /* 1, 2, ..., N/2, N/2, ..., 1 */
        for (i = 0; i < N / 2; i++) A[i] = i + 1;
        for (i = N / 2; i < N; i++) A[i] = N - i;
        break;
    case 6: { /* 머서의 median-of-3 킬러 (N = 2k, k 짝수)
                 예: N = 20 -> 1 11 3 13 5 15 7 17 9 19 2 4 6 8 10 12 14 16 18 20 */
        int k = N / 2;
        for (i = 0; i < k; i += 2) { A[i] = i + 1; A[i + 1] = k + i + 1; }
        for (i = 0; i < k; i++) A[k + i] = 2 * (i + 1);
        break;
    }
    }
}

int main(void) {
    static const char* names[] = {
        "", "무작위 순열", "정렬됨", "역순", "모두 같음",
        "올라갔다 내려감", "머서 킬러", "맥길로이 적대적 비교"
    };
    static int A[N], B[N];
    double limit = 4.0 * N * log2((double)N);
    int allOk = 1;

    printf("기준: 4 N log2 N = %.0f\n", limit);

    for (int kind = 1; kind <= 6; kind++) {
        makeInput(kind, A);
        memcpy(B, A, sizeof A);
        qsort(B, N, sizeof(int), cmp_qsort);       /* 정답 */

        ncmp = 0;
        introSort(A, N, cmp_int);

        int sorted = (memcmp(A, B, sizeof A) == 0);
        int ok = sorted && ncmp <= limit;
        allOk &= ok;
        printf("%d. %-24s 비교 %8lld회  정렬 %s  %s\n",
               kind, names[kind], ncmp, sorted ? "맞음" : "틀림", ok ? "OK" : "FAIL");
    }

    /* 7. 맥길로이: 배열에는 원소 번호, 값은 비교하는 순간에 정해진다 */
    val = malloc(N * sizeof(int));
    int* seen = calloc(N, sizeof(int));
    gas = N; nsolid = 0; candidate = 0;
    for (int i = 0; i < N; i++) { val[i] = gas; A[i] = i; }

    ncmp = 0;
    introSort(A, N, cmp_adv_counted);

    int sorted = 1;
    for (int i = 0; i < N; i++) {                   /* 0 ~ N-1의 순열인지 */
        if (A[i] < 0 || A[i] >= N || seen[A[i]]) { sorted = 0; break; }
        seen[A[i]] = 1;
    }
    for (int i = 1; sorted && i < N; i++)           /* 정해진 값 기준으로 정렬됐는지 */
        if (val[A[i - 1]] > val[A[i]]) sorted = 0;

    int ok = sorted && ncmp <= limit;
    allOk &= ok;
    printf("7. %-24s 비교 %8lld회  정렬 %s  %s\n",
           names[7], ncmp, sorted ? "맞음" : "틀림", ok ? "OK" : "FAIL");

    free(val);
    free(seen);
    printf(allOk ? "\n모두 통과\n" : "\n실패한 항목이 있습니다\n");
    return allOk ? 0 : 1;
}
```

컴파일은 `log2` 때문에 수학 라이브러리를 붙여 주세요.

```
gcc -O2 -std=c99 -o introsort introsort.c -lm
```

## 비교 횟수가 기준 안에 드는 이유

기준은 4 × 20,000 × log₂20,000 ≈ 4 × 285,754 ≈ **1,143,000회**입니다.

**최악의 입력(머서 킬러, 맥길로이, 그리고 피벗이 쏠리는 올라갔다 내려가는 배열)**

올라갔다 내려가는 배열은 첫 분할에서 세 값이 1, N/2, 1이라 중앙값이 1이 됩니다. 이런 입력에서는 깊이 제한에 걸린다고 보고 계산하는 게 안전합니다.

- 깊이 제한에 걸리기 전까지 분할 28단계를 거칩니다. 한 단계에서 비교는 구간 크기와 비슷하게(크기 + 몇 번) 듭니다. 원소 하나가 들어가는 분할은 많아야 28번이므로 다 합쳐도 약 28 × 20,000 ≈ **56만 회**입니다.
- 남은 원소(거의 2만 개)를 힙 정렬합니다.
  - 일반 힙 정렬은 약 2N log₂N ≈ 55만~57만 회가 듭니다. 앞의 56만 회와 합치면 **약 111만~113만 회**로 기준에 거의 닿습니다. 입력에 따라 넘을 수도 있습니다.
  - 상향식 힙 정렬은 보통 N log₂N + O(N) ≈ 30만~33만 회입니다. 합치면 **약 90만 회**로 여유가 20만 회 넘게 남습니다. 상향식 힙 정렬의 최악으로 알려진 약 1.5 N log₂N(≈ 43만 회)을 넣어도 100만 회 안팎이라 기준 아래입니다.

정리하면 "깊이 제한 2log₂N"과 "일반 힙 정렬"을 그대로 조합하면 이 기준에는 아슬아슬합니다. 힙 정렬 쪽 비교를 반으로 줄인 것이 이 문제의 핵심입니다.

**보통의 입력(무작위, 정렬됨, 역순, 모두 같음)**

- 정렬됨, 역순: 세 값의 중앙값이 정확히 가운데 값이어서 거의 반씩 나뉩니다.
- 모두 같음: Hoare 분할이 같은 값에서도 멈추고 교환하므로 정확히 반으로 나뉩니다. 원래의 Lomuto 분할이었다면 하나씩만 떨어져 나가서 깊이 제한까지 가야 했던 경우입니다.
- 무작위: 세 값의 중앙값 퀵 정렬의 평균인 약 1.19 N log₂N 수준입니다.

이 네 가지는 모두 대략 N log₂N 근처, 즉 30만 회 안팎으로 예상합니다.

위 숫자는 코드 구조로 계산한 추정치이고 제가 직접 실행해서 얻은 값은 아닙니다. `main`이 일곱 가지 입력의 실제 비교 횟수와 정렬 결과를 출력하니, 한 번 돌려서 확인해 보시길 권합니다.

## 참고

- 머서 킬러 수열은 머서의 논문에 나온 구성(N = 20이면 `1 11 3 13 5 15 7 17 9 19 2 4 6 8 10 12 14 16 18 20`)을 그대로 만들었습니다. 이 수열은 원래 "처음, 가운데, 끝" 세 값의 중앙값을 쓰는 특정 구현을 겨냥한 것입니다. 그래서 위 분할 방식에서는 덜 치명적일 수 있습니다. 어느 쪽이든 깊이 제한 때문에 위의 최악 계산 범위 안에 들어갑니다.
- 맥길로이 비교 함수는 비교 순서에 따라 값을 정하는 방식이라, 어떤 퀵 정렬이든 분할을 한쪽으로 몰아갑니다. 그래서 이 입력에서는 거의 확실하게 깊이 제한에 걸려 힙 정렬로 넘어갑니다. 위 계산의 "약 90만 회" 시나리오가 바로 이 경우입니다.
- `CUTOFF`(16)를 0~1로 줄이면 삽입 정렬 없이 순수 퀵 정렬과 힙 정렬만으로 동작합니다. 다만 `partitionMed3`는 원소가 3개 이상일 때만 불러야 하므로, 그때는 크기 2인 구간을 따로 처리해야 합니다.
