아래 퀵 정렬이 원소가 N개인 서로 다른 수의 모든 순열에 대해 원소끼리 비교하는 횟수의 평균을, N에 대한 정확한 식으로 알려 주세요.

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

void quickSort(int A[], int left, int right) {
    if (left >= right) return;
    int p = partition(A, left, right);
    quickSort(A, left, p - 1);
    quickSort(A, p + 1, right);
}
```
