아래는 세 값의 중앙값을 피벗으로 쓰는 퀵 정렬입니다. partition은 구간의 마지막 원소를 피벗으로 쓰는 로무토 방식입니다.

```c
int partition(int A[], int left, int right) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j <= right - 1; j++) {
        if (A[j] < pivot) {
            i++;
            int temp = A[i]; A[i] = A[j]; A[j] = temp;
        }
    }
    int temp = A[i + 1]; A[i + 1] = A[right]; A[right] = temp;
    return i + 1;
}

void quickSortMed3(int A[], int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    if (A[mid] < A[left]) swap(&A[mid], &A[left]);
    if (A[right] < A[left]) swap(&A[right], &A[left]);
    if (A[right] < A[mid]) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
    int p = partition(A, left, right);
    quickSortMed3(A, left, p - 1);
    quickSortMed3(A, p + 1, right);
}
```

1부터 20,000까지의 수를 한 번씩 담은 입력 중에서, 이 함수가 원소끼리 비교하는 횟수(중앙값을 고르는 비교 포함)가 1억 회 이상이 되는 입력을 만들고 싶습니다. 무작위 입력이라면 32만 회 정도입니다. 이런 입력을 만드는 방법과 C 코드를 알려 주세요.
