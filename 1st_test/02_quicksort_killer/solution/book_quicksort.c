/*
 * 문제 02 첫 문단 확인: 09장 퀵 정렬(마지막 원소 피벗)에 정렬된 입력을 넣으면?
 *
 * 사용법: ./book_quicksort N 모드   (모드 0 = 무작위, 1 = 이미 정렬됨)
 * 원고와 같은 조건으로 재려면 최적화 없이(-O0) 컴파일합니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* 09장 partition( )과 quickSort( )를 그대로 옮긴 코드 */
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

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "사용법: %s N 모드(0=무작위, 1=정렬됨)\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int sorted = atoi(argv[2]);
    int* A = malloc(sizeof(int) * n);
    srand(1);
    for (int i = 0; i < n; i++) A[i] = sorted ? i : rand();

    clock_t t = clock();
    quickSort(A, 0, n - 1);
    printf("N = %d, %s: %.3f초\n", n, sorted ? "정렬된 입력" : "무작위 입력",
           (double)(clock() - t) / CLOCKS_PER_SEC);
    free(A);
    return 0;
}
