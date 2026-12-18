/* 인트로 정렬: 세 값의 중앙값 퀵 정렬 + 깊이 한도 2*floor(log2 N) + 힙 정렬
 * cmp(a, b)는 a가 앞이면 음수, 같으면 0, a가 뒤면 양수를 돌려준다고 봅니다.
 * 원소끼리의 비교는 모두 cmp로만 합니다. */

static void introSwap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* 로무토 분할: A[right]가 피벗, 비교는 right - left번 */
static int introPartition(int A[], int left, int right, int (*cmp)(int, int)) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) < 0) {
            i++;
            if (i != j) introSwap(&A[i], &A[j]);
        }
    }
    introSwap(&A[i + 1], &A[right]);
    return i + 1;
}

/* H[0..n-1]에서 root를 아래로 내린다. 한 층에 비교는 많아야 두 번 */
static void introSiftDown(int H[], int n, int root, int (*cmp)(int, int)) {
    int x = H[root];
    for (;;) {
        int child = 2 * root + 1;
        if (child >= n) break;
        if (child + 1 < n && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(x, H[child]) >= 0) break;
        H[root] = H[child];
        root = child;
    }
    H[root] = x;
}

static void introHeapSort(int H[], int n, int (*cmp)(int, int)) {
    for (int i = n / 2 - 1; i >= 0; i--) introSiftDown(H, n, i, cmp);
    for (int end = n - 1; end > 0; end--) {
        introSwap(&H[0], &H[end]);
        introSiftDown(H, end, 0, cmp);
    }
}

static void introRec(int A[], int left, int right, int depth, int limit,
                     int (*cmp)(int, int)) {
    if (left >= right) return;
    int len = right - left + 1;
    if (depth >= limit) {
        introHeapSort(A + left, len, cmp);
        return;
    }
    if (len == 2) {
        if (cmp(A[right], A[left]) < 0) introSwap(&A[left], &A[right]);
        return;
    }

    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) introSwap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) introSwap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) introSwap(&A[right], &A[mid]);
    if (len == 3) return;

    /* A[left] <= 중앙값 <= A[right]가 이미 확인됐으므로 양 끝은 다시 비교하지 않는다.
     * 그래서 길이 len인 구간의 분할 비교는 3 + (len - 3) = len번이다. */
    introSwap(&A[mid], &A[right - 1]);
    int p = introPartition(A, left + 1, right - 1, cmp);
    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n <= 1) return;
    int lg = 0;
    for (int m = n; m > 1; m /= 2) lg++;
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
