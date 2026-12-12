/*
 * 12장 부분집합 합 백트래킹이 몇 번 호출되는지를 직접 돌리지 않고
 * 14장의 표 채우기(동적 계획법)로 정확히 셉니다.
 *
 * calls(start, sum) = start부터 고를 차례이고 지금까지 합이 sum인 호출이
 *                     자기 자신을 포함해 만드는 호출 수
 * 책의 코드가 바로 끝나는 경우(합이 목푯값과 같음, 고를 수가 없음,
 * 남은 수를 다 더해도 모자람)는 1이고, 그 밖에는
 * 1 + (num = start, start+1, ... 중 sum + num <= 목푯값인 것들의 calls(num+1, sum+num) 합)
 * 입니다. 표의 칸은 (N + 2) × (목푯값 + 1)개뿐이라 순식간에 끝납니다.
 *
 * 실행: ./subset_dp N 목푯값        한 경우만 계산
 *       ./subset_dp < in11.txt      줄마다 "N 목푯값"을 읽어 "N 목푯값 호출수 해의수"를 출력
 *                                   (해의 수는 합이 목푯값이 되는 부분집합의 수, 백트래킹이 해를 찾는 횟수)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef unsigned __int128 u128;
#define MAXN 100
#define MAXT 5050

static u128 C[MAXN + 2][MAXT + 1];
static u128 S[MAXN + 2][MAXT + 1];   /* 같은 호출 아래에서 찾는 해의 수 */

static int maxRemainingSum(int start, int N)
{
    if (start > N) return 0;
    return (start + N) * (N - start + 1) / 2;
}

static u128 count_calls(int N, int target)
{
    for (int start = N + 1; start >= 1; start--) {
        for (int sum = target; sum >= 0; sum--) {
            if (sum == target || start > N || sum + maxRemainingSum(start, N) < target) {
                C[start][sum] = 1;
                S[start][sum] = sum == target;
                continue;
            }
            u128 c = 1, sol = 0;
            for (int num = start; num <= N && sum + num <= target; num++) {
                c += C[num + 1][sum + num];
                sol += S[num + 1][sum + num];
            }
            C[start][sum] = c;
            S[start][sum] = sol;
        }
    }
    return C[1][0];
}

static void print_u128(u128 x)
{
    char buf[48]; int i = 47; buf[i] = '\0';
    if (x == 0) buf[--i] = '0';
    while (x > 0) { buf[--i] = (char)('0' + (int)(x % 10)); x /= 10; }
    fputs(buf + i, stdout);
}

static int valid(int N, int target)
{
    return N >= 1 && N <= MAXN && target >= 0 && target <= MAXT;
}

int main(int argc, char **argv)
{
    if (argc >= 3) {
        int N = atoi(argv[1]), target = atoi(argv[2]);
        if (!valid(N, target)) { fprintf(stderr, "1 <= N <= %d, 0 <= 목푯값 <= %d\n", MAXN, MAXT); return 1; }
        clock_t s = clock();
        u128 c = count_calls(N, target);
        double ms = 1000.0 * (double)(clock() - s) / CLOCKS_PER_SEC;
        printf("N = %d, 목푯값 = %d\n호출 수: ", N, target);
        print_u128(c);
        printf("\n걸린 시간: %.3f밀리초\n", ms);
        return 0;
    }
    int N, target;
    while (scanf("%d %d", &N, &target) == 2) {
        if (!valid(N, target)) { fprintf(stderr, "범위를 벗어난 입력: %d %d\n", N, target); return 1; }
        printf("%d %d ", N, target);
        print_u128(count_calls(N, target));
        putchar(' ');
        print_u128(S[1][0]);
        putchar('\n');
    }
    return 0;
}
