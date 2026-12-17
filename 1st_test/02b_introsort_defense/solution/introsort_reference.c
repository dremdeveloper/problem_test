/*
 * 문제 02 참고 답안: 원고의 세 값의 중앙값 퀵 정렬을 인트로 정렬로 고친 것
 *
 * 재귀 깊이가 DEPTH_FACTOR × ⌊log₂n⌋에 이르면 그 구간은 퀵 정렬을 멈추고 힙 정렬로 마무리합니다.
 * 원소끼리는 cmp로만 비교합니다(음수면 a < b). 힙 정렬 부분도 마찬가지입니다.
 * 확인: gcc -O2 ../check/harness02.c introsort_reference.c -o check02 -lm && ./check02
 * 깊이 한도를 바꿔 보려면 -DDEPTH_FACTOR=1 또는 -DDEPTH_FACTOR=4를 붙여 컴파일합니다.
 */
#ifndef DEPTH_FACTOR
#define DEPTH_FACTOR 2
#endif

typedef int (*cmp_t)(int, int);

static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }

/* 09장 partition( ): 마지막 원소를 피벗으로 씁니다. */
static int partition(int A[], int left, int right, cmp_t cmp)
{
    int pivot = A[right], i = left - 1;
    for (int j = left; j <= right - 1; j++)
        if (cmp(A[j], pivot) < 0) { i++; swap(&A[i], &A[j]); }
    swap(&A[i + 1], &A[right]);
    return i + 1;
}

/* 원고의 세 값의 중앙값: 왼쪽, 가운데, 오른쪽 중 가운데 값을 맨 오른쪽으로 옮깁니다. */
static void med3_pivot(int A[], int left, int right, cmp_t cmp)
{
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
}

static void sift_down(int A[], int i, int n, cmp_t cmp)
{
    for (;;) {
        int l = 2 * i + 1, r = l + 1, g = i;
        if (l < n && cmp(A[l], A[g]) > 0) g = l;
        if (r < n && cmp(A[r], A[g]) > 0) g = r;
        if (g == i) return;
        swap(&A[i], &A[g]);
        i = g;
    }
}

static void heap_sort(int A[], int n, cmp_t cmp)
{
    for (int i = n / 2 - 1; i >= 0; i--) sift_down(A, i, n, cmp);
    for (int e = n - 1; e > 0; e--) { swap(&A[0], &A[e]); sift_down(A, 0, e, cmp); }
}

static void intro_rec(int A[], int left, int right, int depth, cmp_t cmp)
{
    if (left >= right) return;
    if (depth == 0) { heap_sort(A + left, right - left + 1, cmp); return; }
    med3_pivot(A, left, right, cmp);
    int p = partition(A, left, right, cmp);
    intro_rec(A, left, p - 1, depth - 1, cmp);
    intro_rec(A, p + 1, right, depth - 1, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int))
{
    int lg = 0;
    while ((1L << (lg + 1)) <= n) lg++;      /* lg = ⌊log₂n⌋ */
    intro_rec(A, 0, n - 1, DEPTH_FACTOR * lg, cmp);
}
