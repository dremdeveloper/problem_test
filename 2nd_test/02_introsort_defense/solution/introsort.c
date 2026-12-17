/* 문제 02 2차 풀이. -D 옵션으로 흔한 구현 차이를 바꿔 가며 기준 4배가 공정한지 봅니다.
 * DEPTH: 깊이 한도 배수(기본 2)  STRICT: 1이면 한도에 닿자마자 힙 정렬(>=), 0이면 넘을 때(>)
 * HEAPCUT: 이보다 짧으면 삽입 정렬(기본 0: 쓰지 않음)  LAZY: 중앙값 비교를 조건마다 따로 하지 않고 최대 3번
 * SMALL3: 길이 3 이하 구간은 중앙값 정렬만으로 끝냄  DIRECT: 일부러 cmp를 거치지 않는 오류
 * LOSE: 일부러 원소를 덮어쓰는 오류 */
#ifndef DEPTH
#define DEPTH 2
#endif
#ifndef STRICT
#define STRICT 0
#endif
#ifndef HEAPCUT
#define HEAPCUT 0
#endif
static int (*C)(int, int);

static void sw(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void down(int *A, int i, int n) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
#ifdef FLOYD
        /* 큰 자식을 먼저 고르고 부모와 비교 */
        if (l >= n)
            return;
        m = l;
        if (r < n && C(A[r], A[l]) > 0)
            m = r;
        if (C(A[m], A[i]) <= 0)
            return;
#else
        if (l < n && C(A[l], A[m]) > 0)
            m = l;
        if (r < n && C(A[r], A[m]) > 0)
            m = r;
        if (m == i)
            return;
#endif
        sw(&A[i], &A[m]);
        i = m;
    }
}

static void heapsort_(int *A, int n) {
    for (int i = n / 2 - 1; i >= 0; i--)
        down(A, i, n);
    for (int e = n - 1; e > 0; e--) {
        sw(&A[0], &A[e]);
        down(A, 0, e);
    }
}

static int part(int *A, int l, int r) {
    int p = A[r], i = l - 1;
    for (int j = l; j < r; j++)
#ifdef DIRECT
        if (A[j] <= p)
            sw(&A[++i], &A[j]);
#elif defined(LT)
        if (C(A[j], p) < 0)
            sw(&A[++i], &A[j]);
#else
        if (C(A[j], p) <= 0)
            sw(&A[++i], &A[j]);
#endif
    sw(&A[i + 1], &A[r]);
    return i + 1;
}

static void rec(int *A, int l, int r, int d, int lim) {
    if (l >= r)
        return;
    if (r - l + 1 <= HEAPCUT) {
        for (int i = l + 1; i <= r; i++)
            for (int j = i; j > l && C(A[j - 1], A[j]) > 0; j--)
                sw(&A[j - 1], &A[j]);
        return;
    }
    if (STRICT ? d >= lim : d > lim) {
        heapsort_(A + l, r - l + 1);
        return;
    }
    int m = l + (r - l) / 2;
    if (C(A[m], A[l]) < 0)
        sw(&A[m], &A[l]);
    if (C(A[r], A[l]) < 0)
        sw(&A[r], &A[l]);
    if (C(A[r], A[m]) < 0)
        sw(&A[r], &A[m]);
    sw(&A[m], &A[r]);
    int p = part(A, l, r);
    rec(A, l, p - 1, d + 1, lim);
    rec(A, p + 1, r, d + 1, lim);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    C = cmp;
    int lg = 0;
    while ((2LL << lg) <= n)
        lg++;
#ifdef NOLIMIT
    rec(A, 0, n - 1, 0, 1 << 30);
#else
    rec(A, 0, n - 1, 0, DEPTH * lg);
#endif
#ifdef LOSE
    if (n > 1)
        A[0] = A[1];
#endif
}
