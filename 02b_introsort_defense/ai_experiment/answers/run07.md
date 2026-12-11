## 원래 코드가 느려지는 이유

느려지는 원인은 두 가지입니다.

1. **같은 값이 많을 때 (입력 4)**
   `partition`은 `cmp(A[j], pivot) < 0`인 원소만 왼쪽으로 보냅니다. 그래서 피벗과 같은 원소는 모두 오른쪽에 남습니다. 모든 값이 같으면 매번 "왼쪽 0개, 오른쪽 n-1개"로 나뉘어 비교가 약 N²/2번 일어납니다. 이 경우는 깊이 제한만 걸어서는 부족합니다. 깊이 한도까지 매 단계 N번씩 비교한 다음 힙 정렬을 또 하게 되므로, 비교 횟수가 4·N log₂N 근처까지 올라갑니다.
2. **세 값의 중앙값을 골라도 나쁜 피벗이 계속 나오는 입력 (입력 5, 6, 7)**
   올라갔다 내려가는 배열, 머서의 킬러 수열, 맥길로이 적대적 비교 함수는 모두 처음·가운데·끝 원소의 중앙값이 계속 한쪽 끝에 가까운 값이 되도록 만듭니다. 이 문제는 피벗을 고르는 방식을 바꿔서는 막을 수 없습니다. 그래서 인트로 정렬의 깊이 제한이 필요합니다.

그래서 아래처럼 고쳤습니다.

- **분할을 호어(Hoare) 방식으로 바꿨습니다.** 양쪽에서 훑다가 피벗과 **같은** 원소에서도 멈추고 교환합니다. 이렇게 하면 같은 값들이 양쪽에 고르게 나뉘어서, 모든 값이 같은 배열도 거의 정확히 반씩 쪼개집니다(비교 약 N log₂N번).
- **재귀 깊이가 2·⌊log₂n⌋을 넘으면 그 구간은 힙 정렬로 넘깁니다.**
- **힙 정렬은 상향식(bottom-up) 힙 정렬로 만들었습니다.** 일반 힙 정렬은 한 단계 내려갈 때마다 비교를 2번 해서 약 2N log₂N번을 비교합니다. 상향식 힙 정렬은 큰 자식을 따라 잎까지 먼저 내려간 뒤 위로 올라오며 자리를 찾기 때문에, 비교가 약 N log₂N번(최악이어도 약 1.5N log₂N번)으로 줄어듭니다. 적대적 입력에서는 퀵 정렬 부분에서 이미 비교를 많이 쓴 상태로 힙 정렬에 들어오므로, 이렇게 줄여 두지 않으면 한도에 바짝 붙습니다.
- 재귀는 작은 쪽으로만 하고 큰 쪽은 반복문으로 처리해서 스택 깊이를 O(log n)으로 묶었습니다.
- 원소끼리의 비교는 힙 정렬을 포함해 모두 `cmp`로만 합니다.

## 인트로 정렬 코드

```c
#include <stddef.h>

static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

/* ---------- 크기 2, 3짜리 구간 ---------- */
static void smallSort(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int n = hi - lo + 1;
    if (n < 2) return;
    if (n == 2) {
        if (cmp(A[hi], A[lo]) < 0) swap(&A[lo], &A[hi]);
        return;
    }
    /* n == 3: 비교-교환 3번으로 정렬 */
    int mid = lo + 1;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi],  A[lo]) < 0) swap(&A[hi],  &A[lo]);
    if (cmp(A[hi],  A[mid]) < 0) swap(&A[hi],  &A[mid]);
}

/* ---------- 상향식(bottom-up) 힙 정렬 ---------- */
/* B[0..m-1]이 힙일 때, B[root]를 제자리로 내려 보낸다. */
static void siftDownBU(int B[], int root, int m, int (*cmp)(int, int)) {
    int x = B[root];
    int j = root;

    /* 1) 큰 자식만 따라 잎까지 내려간다 (단계마다 비교 1번) */
    while (2 * j + 2 < m) {
        j = (cmp(B[2 * j + 1], B[2 * j + 2]) < 0) ? 2 * j + 2 : 2 * j + 1;
    }
    if (2 * j + 1 < m) j = 2 * j + 1;            /* 자식이 하나뿐인 경우 */

    /* 2) 잎에서 위로 올라오며 x보다 작지 않은 첫 자리를 찾는다 */
    while (j != root && cmp(x, B[j]) > 0) {
        j = (j - 1) / 2;
    }

    /* 3) root ~ j 경로의 원소를 한 칸씩 위로 올리고 x를 j에 놓는다 */
    int t = B[j];
    B[j] = x;
    while (j > root) {
        j = (j - 1) / 2;
        int u = B[j];
        B[j] = t;
        t = u;
    }
}

static void heapSortRange(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int* B = A + lo;
    int n = hi - lo + 1;
    for (int i = n / 2 - 1; i >= 0; i--) siftDownBU(B, i, n, cmp);
    for (int m = n - 1; m > 0; m--) {
        swap(&B[0], &B[m]);
        siftDownBU(B, 0, m, cmp);
    }
}

/* ---------- 세 값의 중앙값 + 호어 분할 ---------- */
/* 구간 크기가 4 이상일 때만 부른다. 피벗의 최종 위치를 돌려준다. */
static int partitionMed3(int A[], int lo, int hi, int (*cmp)(int, int)) {
    int mid = lo + (hi - lo) / 2;
    if (cmp(A[mid], A[lo]) < 0) swap(&A[mid], &A[lo]);
    if (cmp(A[hi],  A[lo]) < 0) swap(&A[hi],  &A[lo]);
    if (cmp(A[hi],  A[mid]) < 0) swap(&A[hi],  &A[mid]);
    /* 이제 A[lo] <= A[mid] <= A[hi]. 중앙값을 hi-1로 옮겨 피벗으로 쓴다. */
    swap(&A[mid], &A[hi - 1]);
    int pivot = A[hi - 1];

    /* A[lo] <= pivot, A[hi-1] == pivot 이 양쪽 보초 역할을 하므로
       범위 검사가 필요 없다. 피벗과 같은 원소에서도 멈춘다. */
    int i = lo, j = hi - 1;
    for (;;) {
        while (cmp(A[++i], pivot) < 0) ;
        while (cmp(pivot, A[--j]) < 0) ;
        if (i >= j) break;
        swap(&A[i], &A[j]);
    }
    swap(&A[i], &A[hi - 1]);   /* 피벗을 최종 자리에 */
    return i;                  /* A[lo..i-1] <= pivot <= A[i+1..hi] */
}

/* ---------- 인트로 정렬 본체 ---------- */
static void introLoop(int A[], int lo, int hi, int depth, int (*cmp)(int, int)) {
    while (hi - lo + 1 > 3) {
        if (depth == 0) {                 /* 너무 깊어졌으면 힙 정렬로 */
            heapSortRange(A, lo, hi, cmp);
            return;
        }
        depth--;
        int p = partitionMed3(A, lo, hi, cmp);
        /* 작은 쪽만 재귀, 큰 쪽은 반복 → 스택 깊이 O(log n) */
        if (p - lo < hi - p) {
            introLoop(A, lo, p - 1, depth, cmp);
            lo = p + 1;
        } else {
            introLoop(A, p + 1, hi, depth, cmp);
            hi = p - 1;
        }
    }
    smallSort(A, lo, hi, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (A == NULL || n < 2) return;
    int lg = 0;
    for (int m = n; m > 1; m >>= 1) lg++;   /* lg = floor(log2 n) */
    introLoop(A, 0, n - 1, 2 * lg, cmp);
}
```

## 비교 횟수가 한도 안에 들어오는 이유

N = 20,000이면 log₂N ≈ 14.29이고, 한도는 4·N·log₂N ≈ **1,143,000번**입니다. 깊이 한도는 2·⌊log₂N⌋ = 28입니다.

- **좋은 경우 (무작위, 정렬됨, 역순, 모두 같음)**: 세 값의 중앙값과 호어 분할을 쓰면 무작위 입력은 대략 1.2·N log₂N(30만~35만 번) 정도입니다. 정렬된 입력과 역순 입력은 가운데 원소가 정확한 중앙값이라 거의 N log₂N(약 29만 번)이고, 모두 같은 입력도 호어 분할 덕분에 반씩 나뉘어 비슷한 수준입니다. 이런 입력에서는 깊이 한도에 거의 걸리지 않습니다.
- **최악의 경우 (올라갔다 내려가는 배열, 머서 킬러, 맥길로이 적대자)**: 분할이 계속 한쪽으로 쏠려도 퀵 정렬 부분은 깊이 28까지만 진행합니다. 한 깊이에서 하는 비교는 많아야 N번 남짓이므로 퀵 정렬 부분은 약 28·N ≈ 56만 번 이하입니다. 그다음 남은 구간들을 힙 정렬하는데, 구간 크기의 합이 N 이하이므로 상향식 힙 정렬은 힙 만들기 약 2N번에 정렬 단계 약 N log₂N번(최악이어도 1.5·N log₂N ≈ 43만 번)입니다. 이 둘을 더해도 약 100만 번 정도로 114만 번 안에 들어옵니다.

일반 힙 정렬(약 2·N log₂N ≈ 57만 번)을 썼다면 56만 + 57만 = 113만 번 정도가 되어 한도에 거의 붙습니다. 상향식 힙 정렬로 바꾼 이유가 이것입니다.

다만 위 숫자는 분석으로 잡은 추정치이고, 저는 이 코드를 직접 실행해 보지는 않았습니다. 아래 테스트 코드로 일곱 가지 입력을 실제로 돌려서 확인해 보시길 권합니다.

## 테스트 코드 (비교 횟수 세기 + 정렬 결과 확인)

위 인트로 정렬 코드 아래에 붙여서 컴파일하면 됩니다.

```c
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define N 20000

/* ---- 비교 횟수를 세는 래퍼 ---- */
static long long ncmp;
static int (*inner_cmp)(int, int);
static int counting_cmp(int a, int b) { ncmp++; return inner_cmp(a, b); }

static int cmp_int(int a, int b) { return (a > b) - (a < b); }

/* ---- 맥길로이 적대적 비교 함수 ---- */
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

static unsigned rnd(void) { return ((unsigned)rand() << 15) ^ (unsigned)rand(); }

static void report(const char* name, int ok) {
    double limit = 4.0 * N * log2((double)N);
    printf("%-22s cmp = %9lld  (한도 %.0f)  %s  %s\n",
           name, ncmp, limit,
           ncmp <= (long long)limit ? "한도 이내" : "한도 초과",
           ok ? "정렬 OK" : "정렬 실패");
}

static void runPlain(const char* name, int A[]) {
    inner_cmp = cmp_int;
    ncmp = 0;
    introSort(A, N, counting_cmp);
    int ok = 1;
    for (int i = 1; i < N; i++) if (A[i - 1] > A[i]) { ok = 0; break; }
    report(name, ok);
}

int main(void) {
    static int A[N];
    srand(12345);

    /* 1. 무작위 순열 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    for (int i = N - 1; i > 0; i--) { int j = (int)(rnd() % (unsigned)(i + 1)); swap(&A[i], &A[j]); }
    runPlain("1. random", A);

    /* 2. 정렬됨 */
    for (int i = 0; i < N; i++) A[i] = i + 1;
    runPlain("2. sorted", A);

    /* 3. 역순 */
    for (int i = 0; i < N; i++) A[i] = N - i;
    runPlain("3. reversed", A);

    /* 4. 모두 같음 */
    for (int i = 0; i < N; i++) A[i] = 7;
    runPlain("4. all equal", A);

    /* 5. 올라갔다 내려감: 1..N/2, N/2..1 */
    for (int i = 0; i < N / 2; i++) { A[i] = i + 1; A[N - 1 - i] = i + 1; }
    runPlain("5. organ pipe", A);

    /* 6. 머서의 세 값 중앙값 킬러 (k = N/2, k가 짝수일 때) */
    {
        int k = N / 2;
        for (int i = 1; i <= k; i++) {
            if (i % 2 == 1) { A[i - 1] = i; A[i] = k + i; }
            A[k + i - 1] = 2 * i;
        }
    }
    runPlain("6. Musser killer", A);

    /* 7. 맥길로이 적대자: 배열에는 원소 번호, 값은 비교 순간에 결정 */
    {
        val = (int*)malloc(sizeof(int) * N);
        gas = N; nsolid = 0; candidate = 0;
        for (int i = 0; i < N; i++) { val[i] = gas; A[i] = i; }
        inner_cmp = cmp_adv;
        ncmp = 0;
        introSort(A, N, counting_cmp);
        int ok = 1;
        for (int i = 1; i < N; i++) if (val[A[i - 1]] > val[A[i]]) { ok = 0; break; }
        report("7. McIlroy adversary", ok);
        free(val);
    }
    return 0;
}
```

`gcc -O2 introsort.c -lm`로 컴파일하면 일곱 줄이 출력됩니다. 각 줄에 비교 횟수, 한도 안에 들었는지, 정렬이 맞는지가 나옵니다. 머서 킬러 수열을 만드는 코드는 k = N/2가 짝수일 때(N이 4의 배수일 때) 맞게 동작하므로 N = 20,000에서는 문제없습니다.
