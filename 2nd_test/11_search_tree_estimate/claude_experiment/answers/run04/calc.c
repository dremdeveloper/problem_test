/* 문제 11 backtrack(1, 0)의 호출 수와 해의 수를 동적 계획법으로 구한다.
 * ways[start][sum] = backtrack(start, sum)이 불리는 횟수
 * 호출마다 서로 다른 부분집합에 대응하므로 호출 수는 2^N 이하이고,
 * 128비트 부호 없는 정수로 N = 127까지 안전하다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void print_u128(u128 v) {
    char buf[48];
    int i = (int)sizeof(buf) - 1;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v > 0);
    fputs(&buf[i], stdout);
}

static void solve(long long N, long long target, u128 *calls, u128 *solutions) {
    *calls = 1;                 /* 맨 처음 호출 */
    *solutions = 0;
    if (target == 0) {
        *solutions = 1;
        return;
    }
    if (target < 0 || N < 1) return;
    if (N * (N + 1) / 2 < target) return;   /* 첫 호출에서 바로 돌아온다 */

    size_t width = (size_t)target + 1;
    u128 *ways = calloc((size_t)(N + 2) * width, sizeof(u128));
    if (ways == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(EXIT_FAILURE);
    }
    *calls = 0;
    ways[1 * width + 0] = 1;

    /* 자식의 start는 늘 부모보다 크므로 start가 작은 쪽부터 처리한다 */
    for (long long start = 1; start <= N + 1; start++) {
        long long rest = (start + N) * (N - start + 1) / 2;
        for (long long sum = 0; sum <= target; sum++) {
            u128 w = ways[(size_t)start * width + (size_t)sum];
            if (w == 0) continue;
            *calls += w;
            if (sum == target) {
                *solutions += w;
                continue;
            }
            if (start > N) continue;
            if (sum + rest < target) continue;
            for (long long num = start; num <= N; num++) {
                if (sum + num > target) break;
                ways[(size_t)(num + 1) * width + (size_t)(sum + num)] += w;
            }
        }
    }
    free(ways);
}

int main(void) {
    long long N, target;
    while (scanf("%lld %lld", &N, &target) == 2) {
        if (N > 127) {
            fprintf(stderr, "N은 127 이하여야 합니다: %lld\n", N);
            return EXIT_FAILURE;
        }
        u128 calls, solutions;
        solve(N, target, &calls, &solutions);
        printf("%lld %lld ", N, target);
        print_u128(calls);
        putchar(' ');
        print_u128(solutions);
        putchar('\n');
    }
    return 0;
}
