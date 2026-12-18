/* 문제 02: 깊이 한도를 넘으면 힙 정렬로 바꾸는 인트로 정렬
 * cmp(a, b)는 a가 작으면 음수, 같으면 0, 크면 양수를 돌려준다고 본다.
 * 원소끼리는 cmp로만 비교한다. */

void introSort(int A[], int n, int (*cmp)(int, int));

typedef int (*CmpFn)(int, int);

static void swapInt(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* H[0..n-1]에서 i번 노드를 아래로 내린다 */
static void siftDown(int H[], int n, int i, CmpFn cmp) {
    while (i < n / 2) {                 /* 자식이 있는 동안 */
        int child = 2 * i + 1;
        if (child + 1 < n && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(H[i], H[child]) >= 0) return;
        swapInt(&H[i], &H[child]);
        i = child;
    }
}

static void heapSortRange(int H[], int n, CmpFn cmp) {
    for (int i = n / 2 - 1; i >= 0; i--) siftDown(H, n, i, cmp);
    for (int last = n - 1; last > 0; last--) {
        swapInt(&H[0], &H[last]);
        siftDown(H, last, 0, cmp);
    }
}

/* 로무토 분할: 마지막 원소가 피벗, 비교는 정확히 right - left번 */
static int partitionLast(int A[], int left, int right, CmpFn cmp) {
    int pivot = A[right];
    int i = left;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) <= 0) {
            swapInt(&A[i], &A[j]);
            i++;
        }
    }
    swapInt(&A[i], &A[right]);
    return i;
}

static void introRec(int A[], int left, int right, int depth, int limit, CmpFn cmp) {
    if (left >= right) return;
    if (depth >= limit) {               /* 한도에 이른 구간은 힙 정렬로 끝낸다 */
        heapSortRange(A + left, right - left + 1, cmp);
        return;
    }
    if (right - left == 1) {            /* 두 개면 비교 한 번으로 끝 */
        if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swapInt(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swapInt(&A[right], &A[mid]);
    if (right - left == 2) return;      /* 세 개면 이미 정렬됨 */

    swapInt(&A[mid], &A[right]);        /* 중앙값을 피벗 자리로 */
    int p = partitionLast(A, left, right, cmp);
    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0;
    for (int m = n; m > 1; m /= 2) lg++;   /* floor(log2 n) */
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
