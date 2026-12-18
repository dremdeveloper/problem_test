/* 문제 11: 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 센다.
 *
 * cur[s] = backtrack(start, s)가 불리는 횟수
 * acc[s] = 지금까지의 start에서 for 문까지 들어간, 합이 s인 호출의 수
 * for 문에서 num을 고르면 (num + 1, s + num)을 부르므로
 * start = num + 1에서의 cur[s + num]은 acc[s]와 같다.
 * 시간 O(N * 목푯값), 메모리 O(목푯값) */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void print_u128(u128 v) {
    char buf[48];
    int i = (int)sizeof buf - 1;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v > 0);
    fputs(&buf[i], stdout);
}

static void count_calls(long long n, long long target, u128 *calls, u128 *solutions) {
    *calls = 1;
    *solutions = 0;
    if (target == 0) { /* 첫 호출에서 바로 해가 된다 */
        *solutions = 1;
        return;
    }
    /* 첫 호출에서 바로 돌아오는 경우 */
    if (target < 0 || n <= 0 || n * (n + 1) / 2 < target) return;

    size_t size = (size_t)target + 1;
    u128 *cur = calloc(size, sizeof *cur);
    u128 *acc = calloc(size, sizeof *acc);
    if (cur == NULL || acc == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }

    *calls = 0;
    cur[0] = 1;
    for (long long start = 1; start <= n + 1; start++) {
        long long rest = (start + n) * (n - start + 1) / 2; /* start..n의 합 */
        for (long long s = 0; s <= target; s++) {
            if (cur[s] == 0) continue;
            *calls += cur[s];
            if (s == target) {
                *solutions += cur[s];
            } else if (start <= n && s + rest >= target) {
                acc[s] += cur[s];
            }
        }
        if (start > n) break;
        /* num = start를 고른 호출들이 다음 start의 cur가 된다 */
        for (long long s = 0; s <= target; s++) {
            cur[s] = s >= start ? acc[s - start] : 0;
        }
    }
    free(cur);
    free(acc);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        u128 calls, solutions;
        count_calls(n, target, &calls, &solutions);
        printf("%lld %lld ", n, target);
        print_u128(calls);
        putchar(' ');
        print_u128(solutions);
        putchar('\n');
    }
    return 0;
}
