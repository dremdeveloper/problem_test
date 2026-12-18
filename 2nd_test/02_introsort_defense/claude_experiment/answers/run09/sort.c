/* 문제 02: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬.
 * 원소끼리는 cmp로만 비교한다. cmp(a, b)는 a가 앞이면 음수, 같으면 0, 뒤면 양수. */

typedef int (*CmpFn)(int, int);

static void isSwap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* H[0..n-1]에서 i번 원소를 내려보내 최대 힙 성질을 회복한다. */
static void isSiftDown(int H[], int n, int i, CmpFn cmp) {
    int x = H[i];
    for (;;) {
        int c = 2 * i + 1;
        if (c >= n) break;
        if (c + 1 < n && cmp(H[c], H[c + 1]) < 0) c++;
        if (cmp(x, H[c]) >= 0) break;
        H[i] = H[c];
        i = c;
    }
    H[i] = x;
}

static void isHeapSort(int H[], int n, CmpFn cmp) {
    for (int i = n / 2 - 1; i >= 0; i--) isSiftDown(H, n, i, cmp);
    for (int last = n - 1; last > 0; last--) {
        isSwap(&H[0], &H[last]);
        isSiftDown(H, last, 0, cmp);
    }
}

/* 09장의 로무토 분할. 피벗은 A[right]. */
static int isPartition(int A[], int left, int right, CmpFn cmp) {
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

static void isSortRange(int A[], int left, int right, int depth, int limit, CmpFn cmp) {
    if (left >= right) return;
    if (depth >= limit) {
        isHeapSort(A + left, right - left + 1, cmp);
        return;
    }
    if (right - left == 1) {
        if (cmp(A[right], A[left]) < 0) isSwap(&A[left], &A[right]);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) isSwap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) isSwap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) isSwap(&A[right], &A[mid]);
    if (right - left == 2) return; /* 세 개는 이미 정렬됐다 */

    isSwap(&A[mid], &A[right]);
    int p = isPartition(A, left, right, cmp);
    isSortRange(A, left, p - 1, depth + 1, limit, cmp);
    isSortRange(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n <= 1) return;
    int lg = 0; /* floor(log2 n) */
    for (int m = n; m > 1; m /= 2) lg++;
    isSortRange(A, 0, n - 1, 0, 2 * lg, cmp);
}
