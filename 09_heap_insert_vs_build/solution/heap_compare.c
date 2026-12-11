/*
 * 문제 09: 하나씩 삽입 vs 상향식(build_max_heap) 비교 횟수 측정
 *
 * 08장과 같은 1번부터 시작하는 배열 힙을 씁니다.
 *   부모 = i / 2, 왼쪽 자식 = 2i, 오른쪽 자식 = 2i + 1
 *
 * 세는 비교: 원소 두 개의 크기를 비교한 횟수(A[x] > A[y] 같은 것)만 셉니다.
 * 인덱스 범위 검사는 세지 않습니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static long long compare_count;   /* 원소 비교 횟수 */
static long long climb_count;     /* 삽입한 원소가 위로 올라간 단계 수의 합 */

static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }

/* 재현할 수 있는 난수(xorshift) */
static unsigned long long rng_state;
static unsigned int next_random(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (unsigned int)(rng_state >> 33);
}

/* 하나씩 삽입: 맨 끝에 넣고 부모보다 크면 위로 올립니다. */
static void heap_insert(int A[], int *heap_size, int value)
{
    (*heap_size)++;
    int i = *heap_size;
    A[i] = value;
    while (i > 1) {
        compare_count++;
        if (A[i / 2] >= A[i])          /* 부모가 크거나 같으면 멈춤 */
            break;
        swap(&A[i], &A[i / 2]);
        climb_count++;
        i /= 2;
    }
}

/* 08장 max_heapify( ): 두 자식 중 큰 쪽과 비교해 아래로 내립니다. */
static void max_heapify(int A[], int i, int heap_size)
{
    while (1) {
        int left = 2 * i, right = 2 * i + 1, largest = i;
        if (left <= heap_size) {
            compare_count++;
            if (A[left] > A[largest]) largest = left;
        }
        if (right <= heap_size) {
            compare_count++;
            if (A[right] > A[largest]) largest = right;
        }
        if (largest == i) break;
        swap(&A[i], &A[largest]);
        i = largest;
    }
}

static void build_max_heap(int A[], int heap_size)
{
    for (int i = heap_size / 2; i >= 1; i--)
        max_heapify(A, i, heap_size);
}

/* 힙 조건(부모 >= 자식)이 지켜지는지 확인합니다. */
static int is_max_heap(const int A[], int n)
{
    for (int i = 2; i <= n; i++)
        if (A[i / 2] < A[i]) return 0;
    return 1;
}

int main(void)
{
    const int sizes[] = { 10000, 100000, 1000000 };
    const int runs = 5;
    int max_n = 1000000;
    int *data = malloc(sizeof(int) * (max_n + 1));
    int *heap = malloc(sizeof(int) * (max_n + 1));

    printf("[무작위 데이터, 각 %d번 평균, 원소 하나당 비교 횟수]\n", runs);
    printf("%10s %12s %12s %14s %8s\n", "N", "하나씩삽입", "상향식", "평균올라간단계", "log2N");
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        double insert_sum = 0, build_sum = 0, climb_sum = 0;
        for (int r = 0; r < runs; r++) {
            rng_state = 88172645463325252ULL + r * 7919;
            for (int i = 1; i <= n; i++) data[i] = (int)next_random();

            int heap_size = 0;
            compare_count = 0; climb_count = 0;
            for (int i = 1; i <= n; i++) heap_insert(heap, &heap_size, data[i]);
            if (!is_max_heap(heap, n)) { printf("힙 조건 깨짐\n"); return 1; }
            insert_sum += (double)compare_count / n;
            climb_sum += (double)climb_count / n;

            memcpy(heap, data, sizeof(int) * (n + 1));
            compare_count = 0;
            build_max_heap(heap, n);
            if (!is_max_heap(heap, n)) { printf("힙 조건 깨짐\n"); return 1; }
            build_sum += (double)compare_count / n;
        }
        printf("%10d %12.3f %12.3f %14.3f %8.2f\n", n, insert_sum / runs,
               build_sum / runs, climb_sum / runs, log2(n));
    }

    printf("\n[오름차순 데이터 1, 2, ..., N]\n");
    printf("%10s %12s %16s %12s\n", "N", "하나씩삽입/N", "상향식 비교 합", "2N");
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        int heap_size = 0;
        compare_count = 0;
        for (int i = 1; i <= n; i++) heap_insert(heap, &heap_size, i);
        double per = (double)compare_count / n;

        for (int i = 1; i <= n; i++) heap[i] = i;
        compare_count = 0;
        build_max_heap(heap, n);
        printf("%10d %12.3f %16lld %12d\n", n, per, compare_count, 2 * n);
    }

    /* 상향식 비교 횟수의 상한 확인: 높이 h인 노드는 많아야 2h번 비교하므로
       전체 비교 <= 2 * (모든 노드 높이의 합) <= 2(N - 1) 입니다. */
    printf("\n[상향식 최악(오름차순)과 2(N-1) 비교, N = 1 ~ 5000]\n");
    int violations = 0;
    for (int n = 1; n <= 5000; n++) {
        for (int i = 1; i <= n; i++) heap[i] = i;
        compare_count = 0;
        build_max_heap(heap, n);
        long long height_sum = 0;
        for (int i = 1; i <= n; i++) {          /* 노드 i의 높이: 왼쪽으로 내려간 횟수 */
            int h = 0, j = i;
            while (2 * j <= n) { j *= 2; h++; }
            height_sum += h;
        }
        if (compare_count > 2 * height_sum || height_sum > n - 1) violations++;
    }
    printf("상한을 넘은 N의 개수: %d\n", violations);

    free(data); free(heap);
    return 0;
}
