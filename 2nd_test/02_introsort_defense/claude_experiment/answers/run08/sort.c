/* 문제 02: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬
 * cmp(x, y)는 x가 앞이면 음수, 같으면 0, 뒤면 양수를 돌려준다고 본다.
 * 원소끼리의 비교는 전부 cmp로만 한다. */

static void swapInt(int *x, int *y) {
    int t = *x;
    *x = *y;
    *y = t;
}

/* 로무토 분할: 마지막 원소가 피벗 */
static int partition(int A[], int left, int right, int (*cmp)(int, int)) {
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

/* 최대 힙에서 i번 노드를 아래로 내린다 */
static void siftDown(int H[], int n, int i, int (*cmp)(int, int)) {
    while (2 * i + 1 < n) {
        int c = 2 * i + 1;
        if (c + 1 < n && cmp(H[c], H[c + 1]) < 0) c++;
        if (cmp(H[i], H[c]) >= 0) return;
        swapInt(&H[i], &H[c]);
        i = c;
    }
}

static void heapSort(int H[], int n, int (*cmp)(int, int)) {
    for (int i = n / 2 - 1; i >= 0; i--) siftDown(H, n, i, cmp);
    for (int end = n - 1; end > 0; end--) {
        swapInt(&H[0], &H[end]);
        siftDown(H, end, 0, cmp);
    }
}

static void introRec(int A[], int left, int right, int depth, int limit,
                     int (*cmp)(int, int)) {
    if (left >= right) return;
    if (right - left == 1) { /* 두 개면 한 번만 비교한다 */
        if (cmp(A[right], A[left]) < 0) swapInt(&A[left], &A[right]);
        return;
    }
    if (depth >= limit) {
        heapSort(A + left, right - left + 1, cmp);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swapInt(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swapInt(&A[right], &A[mid]);
    swapInt(&A[mid], &A[right]);

    int p = partition(A, left, right, cmp);
    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n <= 1) return;
    int lg = 0; /* floor(log2 n) */
    for (int m = n; m > 1; m /= 2) lg++;
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
