/* 인트로 정렬: 세 값의 중앙값 퀵 정렬 + 깊이 한도에서 힙 정렬
 * cmp(a, b)는 a가 앞이면 음수, 같으면 0, 뒤면 양수를 돌려준다고 가정한다. */

typedef int (*IntroCmp)(int, int);

static void introSwap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* H[0..n-1]에서 i번 원소를 내려보내 최대 힙을 만든다 */
static void introSiftDown(int H[], int i, int n, IntroCmp cmp) {
    int c;
    while ((c = 2 * i + 1) < n) {
        if (c + 1 < n && cmp(H[c], H[c + 1]) < 0) c++;
        if (cmp(H[i], H[c]) >= 0) return;
        introSwap(&H[i], &H[c]);
        i = c;
    }
}

static void introHeapSort(int H[], int n, IntroCmp cmp) {
    for (int i = n / 2 - 1; i >= 0; i--) introSiftDown(H, i, n, cmp);
    for (int end = n - 1; end > 0; end--) {
        introSwap(&H[0], &H[end]);
        introSiftDown(H, 0, end, cmp);
    }
}

/* 로무토 분할: 마지막 원소가 피벗 */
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
    if (depth >= limit) {
        introHeapSort(A + left, right - left + 1, cmp);
        return;
    }
    if (right - left == 1) { /* 두 개면 한 번만 비교한다(자기 자신과의 비교를 피한다) */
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
    if (n <= 1) return;
    int lg = 0;
    for (int m = n; m > 1; m >>= 1) lg++; /* 내림 log2(n) */
    introRec(A, 0, n - 1, 0, 2 * lg, cmp);
}
