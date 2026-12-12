/*
 * 커누스 추정으로 12장 부분집합 합 백트래킹의 호출 수를 어림합니다.
 * 실행: ./subset_knuth N 목푯값 경로수 [씨앗]
 * 예:   ./subset_knuth 36 250 1000000
 * 경로 수를 10배씩 늘려 가며 평균이 어떻게 바뀌는지 함께 보여 줍니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "knuth_common.h"

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "사용법: %s N 목푯값 경로수 [씨앗]\n", argv[0]); return 1; }
    int N = atoi(argv[1]), target = atoi(argv[2]);
    long long paths = atoll(argv[3]);
    if (argc >= 5) set_seed(strtoull(argv[4], NULL, 10));
    if (N < 1 || N > 100 || target < 0 || paths < 1) { fprintf(stderr, "입력 범위를 확인하세요\n"); return 1; }
    clock_t s = clock();
    long double total = 0;
    long long next_report = 1000;
    printf("N = %d, 목푯값 = %d\n", N, target);
    for (long long i = 1; i <= paths; i++) {
        total += one_path(N, target);
        if (i == next_report || i == paths) {
            printf("경로 %12lld개 평균: %.6Le\n", i, total / i);
            if (i == next_report) next_report *= 10;
        }
    }
    printf("걸린 시간: %.2f초\n", (double)(clock() - s) / CLOCKS_PER_SEC);
    return 0;
}
