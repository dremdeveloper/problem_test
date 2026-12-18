/* 문제 11: backtrack( )의 호출 수와 해의 수를 동적 계획법으로 정확히 센다.
 *
 * arrive[sum] : backtrack(s, sum)이 불리는 횟수 (지금 보는 s에 대해)
 * loop[sum]   : 합이 sum이고 for 문이 num = s를 볼 차례인 호출의 수
 * num을 1부터 N까지 올리면서 두 배열만 갱신하므로 시간은 O(N * target)이다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned __int128 Big; /* 호출 수는 2^N 이하이므로 N <= 127이면 넘치지 않는다 */

static void printBig(Big x) {
    char buf[48];
    int i = 47;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(x % 10));
        x /= 10;
    } while (x > 0);
    fputs(buf + i, stdout);
}

static void count(long long N, long long target, Big *calls, Big *solutions) {
    *calls = 1;
    *solutions = 0;
    if (target == 0) { /* 맨 처음 호출이 곧 해 */
        *solutions = 1;
        return;
    }
    /* 맨 처음 호출이 바로 돌아오는 경우 */
    if (target < 0 || N < 1 || N * (N + 1) / 2 < target) return;

    size_t len = (size_t)target + 1;
    Big *arrive = calloc(len, sizeof(Big));
    Big *next = calloc(len, sizeof(Big));
    Big *loop = calloc(len, sizeof(Big));
    if (!arrive || !next || !loop) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }

    *calls = 0;
    arrive[0] = 1;
    for (long long s = 1; s <= N + 1; s++) {
        long long rest = (s + N) * (N - s + 1) / 2; /* s부터 N까지의 합 */

        /* backtrack(s, sum)으로 들어온 호출을 센다 */
        for (long long sum = 0; sum <= target; sum++) {
            Big c = arrive[sum];
            if (c == 0) continue;
            *calls += c;
            if (sum == target) *solutions += c;
            else if (s <= N && sum + rest >= target) loop[sum] += c;
        }
        if (s > N) break;

        /* for 문에서 num = s를 골라 backtrack(s + 1, sum + s)를 부른다 */
        memset(next, 0, len * sizeof(Big));
        for (long long sum = 0; sum + s <= target; sum++) next[sum + s] = loop[sum];

        Big *t = arrive;
        arrive = next;
        next = t;
    }
    free(arrive);
    free(next);
    free(loop);
}

int main(void) {
    long long N, target;
    while (scanf("%lld %lld", &N, &target) == 2) {
        Big calls, solutions;
        count(N, target, &calls, &solutions);
        printf("%lld %lld ", N, target);
        printBig(calls);
        putchar(' ');
        printBig(solutions);
        putchar('\n');
    }
    return 0;
}
