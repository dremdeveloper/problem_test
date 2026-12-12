/*
 * 12장 부분집합 합 백트래킹(backtrack( ))을 그대로 돌리면서
 * 함수가 몇 번 호출되는지와 해가 몇 개인지 셉니다.
 * 책의 코드에서 출력만 빼고, 호출 수와 해의 수를 세는 줄 두 개를 더했습니다.
 *
 * 실행: ./subset_calls N 목푯값
 * 예:   ./subset_calls 20 60      (호출 50643번)
 *       ./subset_calls 36 250     (호출 6291760698번, 수십 초 걸림)
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static long long calls, solutions;

static int maxRemainingSum(int start, int N)
{
    if (start > N) return 0;
    return (start + N) * (N - start + 1) / 2;
}

static void backtrack(int start, int currentSum, int N, int target)
{
    calls++;
    if (currentSum == target) { solutions++; return; }
    if (currentSum > target || start > N) return;
    if (currentSum + maxRemainingSum(start, N) < target) return;
    for (int num = start; num <= N; num++) {
        if (currentSum + num > target) break;
        backtrack(num + 1, currentSum + num, N, target);
    }
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "사용법: %s N 목푯값\n", argv[0]); return 1; }
    int N = atoi(argv[1]), target = atoi(argv[2]);
    if (N < 1 || N > 100 || target < 0) { fprintf(stderr, "1 <= N <= 100, 목푯값 >= 0\n"); return 1; }
    clock_t s = clock();
    backtrack(1, 0, N, target);
    double sec = (double)(clock() - s) / CLOCKS_PER_SEC;
    printf("N = %d, 목푯값 = %d\n", N, target);
    printf("호출 수: %lld\n", calls);
    printf("해의 수: %lld\n", solutions);
    printf("걸린 시간: %.2f초\n", sec);
    return 0;
}
