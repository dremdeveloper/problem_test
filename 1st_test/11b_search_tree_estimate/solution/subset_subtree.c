/*
 * 12장 부분집합 합 백트래킹의 탐색 나무가 얼마나 한쪽으로 치우쳐 있는지 봅니다.
 * 깊이 1부터 지정한 깊이까지, 그 깊이에 있는 호출 하나하나가 거느린 하위 호출 수(자기 포함)를
 * 표 채우기로 정확히 세어 가장 큰 것과 가장 작은 것, 가장 큰 것이 차지하는 비율을 출력합니다.
 * 커누스 추정은 각 깊이에서 자식을 고르게 고르므로, 하위 나무 크기가 이렇게 다르면
 * 큰 쪽을 거의 밟지 못해 작게 어림하는 일이 많아집니다.
 *
 * 실행: ./subset_subtree N 목푯값 깊이
 * 예:   ./subset_subtree 36 250 3
 */
#include <stdio.h>
#include <stdlib.h>

#define MAXN 100
#define MAXT 5050
static unsigned long long C[MAXN + 2][MAXT + 1];

static int maxRemainingSum(int start, int N)
{
    if (start > N) return 0;
    return (start + N) * (N - start + 1) / 2;
}

static int is_leaf(int start, int sum, int N, int target)
{
    return sum == target || start > N || sum + maxRemainingSum(start, N) < target;
}

typedef struct { int start, sum; } Node;

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "사용법: %s N 목푯값 깊이\n", argv[0]); return 1; }
    int N = atoi(argv[1]), target = atoi(argv[2]), depth = atoi(argv[3]);
    if (N < 1 || N > 60 || target < 0 || target > MAXT || depth < 1 || depth > 4) { fprintf(stderr, "1 <= N <= 60, 1 <= 깊이 <= 4\n"); return 1; }
    for (int start = N + 1; start >= 1; start--)
        for (int sum = target; sum >= 0; sum--) {
            if (is_leaf(start, sum, N, target)) { C[start][sum] = 1; continue; }
            unsigned long long c = 1;
            for (int num = start; num <= N && sum + num <= target; num++) c += C[num + 1][sum + num];
            C[start][sum] = c;
        }
    printf("N = %d, 목푯값 = %d, 전체 호출 수 %llu\n", N, target, C[1][0]);
    static Node cur[2000000], nxt[2000000];
    int cn = 1; cur[0].start = 1; cur[0].sum = 0;
    for (int d = 1; d <= depth; d++) {
        int nn = 0;
        for (int i = 0; i < cn; i++) {
            if (is_leaf(cur[i].start, cur[i].sum, N, target)) continue;
            for (int num = cur[i].start; num <= N && cur[i].sum + num <= target; num++) {
                nxt[nn].start = num + 1; nxt[nn].sum = cur[i].sum + num; nn++;
            }
        }
        unsigned long long mx = 0, mn = ~0ULL, all = 0;
        for (int i = 0; i < nn; i++) {
            unsigned long long c = C[nxt[i].start][nxt[i].sum];
            all += c; if (c > mx) mx = c; if (c < mn) mn = c;
        }
        printf("깊이 %d: 호출 %d개, 하위 호출 수 가장 큰 것 %llu, 가장 작은 것 %llu, 가장 큰 것 하나가 이 깊이 전체의 %.1f%%\n",
               d, nn, mx, mn, 100.0 * (double)mx / (double)all);
        for (int i = 0; i < nn; i++) cur[i] = nxt[i];
        cn = nn;
    }
    return 0;
}
