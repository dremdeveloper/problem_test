/* 문제 02 인트로 정렬
 * cmp(a, b)는 qsort( )의 약속을 따른다고 본다.
 * a가 앞이면 음수, 같으면 0, a가 뒤면 양수. 원소끼리는 cmp로만 비교한다. */

typedef int (*IntroCmp)(int, int);

static void introSwap(int *x, int *y) {
    int t = *x;
    *x = *y;
    *y = t;
}

/* H[0..size-1]에서 root 아래를 최대 힙으로 맞춘다. 한 층에 비교는 최대 2회 */
static void introSiftDown(int H[], int root, int size, IntroCmp cmp) {
    while (root < size / 2) { /* 자식이 하나라도 있는 동안 */
        int child = 2 * root + 1;
        if (child + 1 < size && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(H[root], H[child]) >= 0) return;
        introSwap(&H[root], &H[child]);
        root = child;
    }
}

static void introHeapSort(int H[], int size, IntroCmp cmp) {
    for (int i = size / 2 - 1; i >= 0; i--) introSiftDown(H, i, size, cmp);
    for (int end = size - 1; end > 0; end--) {
        introSwap(&H[0], &H[end]);
        introSiftDown(H, 0, end, cmp);
    }
}

/* 로무토 분할. 마지막 원소가 피벗이고 비교는 right - left회 */
static int introPartition(int A[], int left, int right, IntroCmp cmp) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) < 0) {
            i++;
            introSwap(&A[i], &A[j]);
        }
    }
    introSwap(&A[i + 1], &A[right]);
    return i + 1;
}

static void introRec(int A[], int left, int right, int depth, int limit, IntroCmp cmp) {
    if (left >= right) return;
    if (depth >= limit) { /* 너무 깊어진 구간은 힙 정렬로 마무리 */
        introHeapSort(A + left, right - left + 1, cmp);
        return;
    }
    if (right - left == 1) { /* 두 개짜리는 한 번만 비교 */
        if (cmp(A[right], A[left]) < 0) introSwap(&A[right], &A[left]);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) introSwap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) introSwap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) introSwap(&A[right], &A[mid]);
    introSwap(&A[mid], &A[right]);
    int p = introPartition(A, left, right, cmp);
    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0; /* floor(log2 n) */
    for (int t = n; t > 1; t >>= 1) lg++;
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
