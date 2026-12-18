/* 문제 11: backtrack(1, 0)의 호출 수와 해의 수를 끝까지 돌리지 않고 정확히 센다.
 * 상태 (start, sum)으로 들어오는 호출 수를 start 순서로 채운다. 시간 O(N * 목푯값).
 * 호출마다 서로 다른 부분집합이 대응하므로 호출 수는 2^N 이하이고, N <= 127이면 128비트로 충분하다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 Big;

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

static void count(long long n, long long target, Big *calls, Big *solutions) {
    *calls = 1; /* 맨 처음 호출 */
    *solutions = 0;
    if (target == 0) {
        *solutions = 1;
        return;
    }
    /* 첫 호출에서 바로 돌아오는 경우 */
    if (target < 0 || n < 1 || n * (n + 1) / 2 < target) return;

    size_t size = (size_t)target + 1;
    Big *in = calloc(size, sizeof *in);   /* in[s]: 지금 start에서 합이 s인 호출 수 */
    Big *acc = calloc(size, sizeof *acc); /* acc[s]: 지금까지의 start에서 for 문까지 간 호출 수 */
    if (in == NULL || acc == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }

    *calls = 0;
    in[0] = 1;
    for (long long start = 1; start <= n + 1; start++) {
        long long rest = (start + n) * (n - start + 1) / 2;
        for (long long s = 0; s <= target; s++) {
            if (in[s] == 0) continue;
            *calls += in[s];
            if (s == target) {
                *solutions += in[s];
            } else if (start <= n && s + rest >= target) {
                acc[s] += in[s];
            }
        }
        if (start > n) break;
        /* num = start를 고른 호출은 모두 (start + 1, s + start)로 들어간다. */
        for (long long s = 0; s <= target; s++)
            in[s] = s >= start ? acc[s - start] : 0;
    }
    free(in);
    free(acc);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        Big calls, solutions;
        count(n, target, &calls, &solutions);
        printf("%lld %lld ", n, target);
        printBig(calls);
        putchar(' ');
        printBig(solutions);
        putchar('\n');
    }
    return 0;
}
