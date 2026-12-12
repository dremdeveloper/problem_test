/*
 * 커누스 추정의 경로 하나하나가 내는 값이 얼마나 퍼져 있는지 봅니다.
 * 정확한 호출 수(subset_dp로 구한 값)를 함께 주면, 평균과 중앙값이 정확한 값의 몇 배인지,
 * 정확한 값 이상을 낸 경로가 얼마나 드문지, 그 드문 경로가 평균을 얼마나 끌어올리는지 출력합니다.
 *
 * 실행: ./subset_knuth_spread N 목푯값 경로수 정확한호출수 [씨앗]
 * 예:   ./subset_knuth_spread 36 250 1000000 6291760698
 *       ./subset_knuth_spread 20 60 1000000 50643
 */
#include <stdio.h>
#include <stdlib.h>
#include "knuth_common.h"

static int cmp_ld(const void *a, const void *b)
{
    long double x = *(const long double *)a, y = *(const long double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "사용법: %s N 목푯값 경로수 정확한호출수 [씨앗]\n", argv[0]); return 1; }
    int N = atoi(argv[1]), target = atoi(argv[2]);
    long long paths = atoll(argv[3]);
    long double exact = strtold(argv[4], NULL);
    if (argc >= 6) set_seed(strtoull(argv[5], NULL, 10));
    if (N < 1 || N > 100 || target < 0 || paths < 1000 || exact <= 0) { fprintf(stderr, "입력 범위를 확인하세요(경로 수는 1000 이상)\n"); return 1; }
    long double *v = malloc(sizeof *v * (size_t)paths);
    if (!v) { fprintf(stderr, "메모리 부족\n"); return 1; }
    long double total = 0;
    for (long long i = 0; i < paths; i++) { v[i] = one_path(N, target); total += v[i]; }
    qsort(v, (size_t)paths, sizeof *v, cmp_ld);
    long double mean = total / paths, median = v[paths / 2];
    long long at_least = 0; long double sum_at_least = 0;
    for (long long i = 0; i < paths; i++) if (v[i] >= exact) { at_least++; sum_at_least += v[i]; }
    long long top = paths / 1000; long double sum_top = 0;
    for (long long i = paths - top; i < paths; i++) sum_top += v[i];
    printf("N = %d, 목푯값 = %d, 경로 %lld개\n", N, target, paths);
    printf("평균 / 정확한 값: %.3Lf\n", mean / exact);
    printf("중앙값 / 정확한 값: %.3Le\n", median / exact);
    printf("정확한 값 이상을 낸 경로: %.4Lf%%, 그 경로들이 추정값 합에서 차지하는 비율: %.1Lf%%\n",
           100.0L * at_least / paths, 100.0L * sum_at_least / total);
    printf("추정값이 큰 상위 0.1%% 경로가 추정값 합에서 차지하는 비율: %.1Lf%%\n", 100.0L * sum_top / total);
    free(v);
    return 0;
}
