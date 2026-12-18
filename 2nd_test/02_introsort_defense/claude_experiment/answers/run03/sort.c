/* 문제 02: 세 값의 중앙값 퀵 정렬 + 깊이 한도 + 힙 정렬 = 인트로 정렬
 * cmp(x, y)는 x가 앞이면 음수, 같으면 0, 뒤면 양수를 돌려준다고 본다(qsort와 같은 약속).
 * 원소끼리는 cmp로만 비교한다. */

typedef int (*CmpFn)(int, int);

static void swapInt(int *x, int *y) {
    int t = *x;
    *x = *y;
    *y = t;
}

/* H[0..m-1]에서 i번 노드를 제자리까지 내린다. 한 층에 비교는 많아야 두 번이다. */
static void siftDown(int H[], int i, int m, CmpFn cmp) {
    for (;;) {
        int child = 2 * i + 1;
        if (child >= m) return;
        if (child + 1 < m && cmp(H[child], H[child + 1]) < 0) child++;
        if (cmp(H[i], H[child]) >= 0) return;
        swapInt(&H[i], &H[child]);
        i = child;
    }
}

static void heapSortRange(int H[], int m, CmpFn cmp) {
    for (int i = m / 2 - 1; i >= 0; i--) siftDown(H, i, m, cmp);
    for (int last = m - 1; last > 0; last--) {
        swapInt(&H[0], &H[last]);
        siftDown(H, 0, last, cmp);
    }
}

/* depth는 맨 처음 호출이 0이다. limit에 이른 구간은 힙 정렬로 끝낸다. */
static void introRec(int A[], int left, int right, int depth, int limit, CmpFn cmp) {
    int len = right - left + 1;
    if (len < 2) return;
    if (depth >= limit) {
        heapSortRange(A + left, len, cmp);
        return;
    }
    if (len == 2) {
        if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
        return;
    }

    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swapInt(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swapInt(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swapInt(&A[right], &A[mid]);
    if (len == 3) return;

    /* A[left] <= 피벗 <= A[right]는 이미 확인했으므로 다시 비교하지 않는다.
     * 피벗을 right-1에 두고 그 사이의 len-3개만 로무토 방식으로 나눈다.
     * 그래서 길이 len인 구간을 한 번 나누는 데 비교는 정확히 len번이다. */
    swapInt(&A[mid], &A[right - 1]);
    int pivot = A[right - 1];
    int p = left + 1;
    for (int j = left + 1; j < right - 1; j++) {
        if (cmp(A[j], pivot) < 0) {
            swapInt(&A[p], &A[j]);
            p++;
        }
    }
    swapInt(&A[p], &A[right - 1]);

    introRec(A, left, p - 1, depth + 1, limit, cmp);
    introRec(A, p + 1, right, depth + 1, limit, cmp);
}

void introSort(int A[], int n, int (*cmp)(int, int)) {
    if (n < 2) return;
    int lg = 0;
    for (int t = n; t > 1; t >>= 1) lg++; /* lg = floor(log2 n) */
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
