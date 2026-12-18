/* 문제 11 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 구한다.
 * cur[s]    : backtrack(start, s)가 불리는 횟수
 * active[s] : 합이 s인 채로 for 문을 돌고 있어 num = start를 시도하는 호출의 수
 * 시간 O(N * 목푯값), 메모리 O(목푯값) */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void printU128(u128 v) {
    char buf[40];
    int i = 0;
    do {
        buf[i++] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v > 0);
    while (i > 0) putchar(buf[--i]);
}

static void count(long long N, long long target, u128 *calls, u128 *solutions) {
    *calls = 1; /* backtrack(1, 0) */
    *solutions = 0;
    if (target == 0) {
        *solutions = 1;
        return;
    }
    /* 첫 호출에서 바로 돌아오는 경우 */
    if (target < 0 || N < 1 || (1 + N) * N / 2 < target) return;

    size_t size = (size_t)target + 1;
    u128 *cur = calloc(size, sizeof *cur);
    u128 *active = calloc(size, sizeof *active);
    if (cur == NULL || active == NULL) {
        fprintf(stderr, "메모리가 부족합니다.\n");
        exit(1);
    }
    *calls = 0;
    cur[0] = 1;
    for (long long start = 1; start <= N + 1; start++) {
        long long rest = (start + N) * (N - start + 1) / 2;
        for (long long s = 0; s <= target; s++) {
            u128 c = cur[s];
            if (c == 0) continue;
            *calls += c;
            if (s == target) {
                *solutions += c;
                continue;
            }
            if (start > N) continue;
            if (s + rest < target) continue;
            active[s] += c;
        }
        if (start > N) break;
        /* num = start를 골라 backtrack(start + 1, s + start)를 부른다 */
        for (long long s = 0; s <= target; s++)
            cur[s] = s >= start ? active[s - start] : 0;
    }
    free(cur);
    free(active);
}

int main(void) {
    long long N, target;
    while (scanf("%lld %lld", &N, &target) == 2) {
        u128 calls, solutions;
        count(N, target, &calls, &solutions);
        printf("%lld %lld ", N, target);
        printU128(calls);
        putchar(' ');
        printU128(solutions);
        putchar('\n');
    }
    return 0;
}
