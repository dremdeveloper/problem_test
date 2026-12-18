/* 문제 02 인트로 정렬: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬
 * 원소끼리의 비교는 모두 cmp로만 한다. 배열은 교환으로만 바꾼다. */

static void isSwap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* H[0..n-1]에서 i번 노드를 아래로 내린다(최대 힙) */
static void isSiftDown(int H[], int n, int i, int (*cmp)(int, int)) {
    for (;;) {
        int child = 2 * i + 1;
        if (child >= n) return;
        if (child + 1 < n && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(H[i], H[child]) >= 0) return;
        isSwap(&H[i], &H[child]);
        i = child;
    }
}

static void isHeapSort(int H[], int n, int (*cmp)(int, int)) {
    for (int i = n / 2 - 1; i >= 0; i--) isSiftDown(H, n, i, cmp);
    for (int end = n - 1; end > 0; end--) {
        isSwap(&H[0], &H[end]);
        isSiftDown(H, end, 0, cmp);
    }
}

/* 로무토 분할: 마지막 원소가 피벗, 비교는 right - left번 */
static int isPartition(int A[], int left, int right, int (*cmp)(int, int)) {
    int pivot = A[right];
    int i = left;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) < 0) {
            isSwap(&A[i], &A[j]);
            i++;
        }
    }
    isSwap(&A[i], &A[right]);
    return i;
}

static void isSort(int A[], int left, int right, int depth, int limit,
                   int (*cmp)(int, int)) {
    int len = right - left + 1;
    if (len <= 1) return;
    if (len == 2) {
        if (cmp(A[right], A[left]) < 0) isSwap(&A[right], &A[left]);
        return;
    }
    if (depth >= limit) {
        isHeapSort(A + left, len, cmp);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) isSwap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) isSwap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) isSwap(&A[right], &A[mid]);
    if (len == 3) return; /* 세 값이 이미 정렬됐다 */

    isSwap(&A[mid], &A[right]);
    int p = isPartition(A, left, right, cmp);
    isSort(A, left, p - 1, depth + 1, limit, cmp);
    isSort(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n <= 1) return;
    int lg = 0; /* floor(log2 n) */
    for (int m = n; m > 1; m >>= 1) lg++;
    isSort(A, 0, n - 1, 0, 2 * lg, cmp);
}
