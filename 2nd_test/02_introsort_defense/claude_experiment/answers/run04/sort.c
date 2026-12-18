/* 문제 02 인트로 정렬: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬
 * 원소끼리의 비교는 모두 cmp( )로만 한다. */

typedef int (*CmpFn)(int, int);

void introSort(int A[], int n, int (*cmp)(int, int));

static void swapInt(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* 로무토 분할: 마지막 원소가 피벗, 비교는 정확히 (right - left)번 */
static int partitionCmp(int A[], int left, int right, CmpFn cmp) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) < 0) {
            i++;
            swapInt(&A[i], &A[j]);
        }
    }
    swapInt(&A[i + 1], &A[right]);
    return i + 1;
}

/* H[0..size-1]에서 root를 아래로 내려 최대 힙을 만든다 */
static void siftDown(int H[], int size, int root, CmpFn cmp) {
    while (root < size / 2) {           /* 자식이 하나라도 있는 동안 */
        int child = 2 * root + 1;
        if (child + 1 < size && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(H[root], H[child]) >= 0) return;
        swapInt(&H[root], &H[child]);
        root = child;
    }
}

static void heapSortRange(int H[], int size, CmpFn cmp) {
    for (int i = size / 2 - 1; i >= 0; i--) siftDown(H, size, i, cmp);
    for (int last = size - 1; last > 0; last--) {
        swapInt(&H[0], &H[last]);
        siftDown(H, last, 0, cmp);
    }
}

static void introRec(int A[], int left, int right, int depth, int limit, CmpFn cmp) {
    if (left >= right) return;
    if (right - left == 1) {            /* 원소 두 개는 비교 한 번으로 끝낸다 */
        if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
        return;
    }
    if (depth >= limit) {
        heapSortRange(A + left, right - left + 1, cmp);
        return;
    }

    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swapInt(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swapInt(&A[right], &A[mid]);
    if (right - left == 2) return;      /* 원소 세 개는 이미 정렬됐다 */

    swapInt(&A[mid], &A[right]);
    int p = partitionCmp(A, left, right, cmp);
    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0;
    for (int t = n; t > 1; t /= 2) lg++;   /* floor(log2 n) */
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
