/* 문제 02: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬 (인트로 정렬)
 * cmp(a, b)는 a < b이면 음수, 같으면 0, a > b이면 양수를 돌려준다고 본다.
 * 원소끼리의 비교는 모두 cmp를 거친다. */

typedef int (*CmpFn)(int, int);

static void is_swap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* 로무토 분할. 마지막 원소가 피벗이고 비교는 (구간 길이 - 1)번이다. */
static int is_partition(int A[], int left, int right, CmpFn cmp) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j < right; j++) {
        if (cmp(A[j], pivot) < 0) {
            i++;
            is_swap(&A[i], &A[j]);
        }
    }
    is_swap(&A[i + 1], &A[right]);
    return i + 1;
}

/* H[0..n-1]에서 root를 아래로 내려 최대 힙을 만든다. 한 층에 비교는 많아야 2번이다. */
static void is_sift_down(int H[], int n, int root, CmpFn cmp) {
    int x = H[root];
    int i = root;
    while (2 * i + 1 < n) {
        int child = 2 * i + 1;
        if (child + 1 < n && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(x, H[child]) >= 0) break;
        H[i] = H[child];
        i = child;
    }
    H[i] = x;
}

static void is_heap_sort(int H[], int n, CmpFn cmp) {
    for (int i = n / 2 - 1; i >= 0; i--) is_sift_down(H, n, i, cmp);
    for (int last = n - 1; last > 0; last--) {
        is_swap(&H[0], &H[last]);
        is_sift_down(H, last, 0, cmp);
    }
}

static void is_sort(int A[], int left, int right, int depth, int limit, CmpFn cmp) {
    if (left >= right) return;
    if (depth >= limit) {
        is_heap_sort(A + left, right - left + 1, cmp);
        return;
    }
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) is_swap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) is_swap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) is_swap(&A[right], &A[mid]);
    is_swap(&A[mid], &A[right]);
    int p = is_partition(A, left, right, cmp);
    is_sort(A, left, p - 1, depth + 1, limit, cmp);
    is_sort(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n <= 1) return;
    int lg = 0; /* floor(log2 n) */
    for (int t = n; t > 1; t /= 2) lg++;
    is_sort(A, 0, n - 1, 0, 2 * lg, cmp);
}
