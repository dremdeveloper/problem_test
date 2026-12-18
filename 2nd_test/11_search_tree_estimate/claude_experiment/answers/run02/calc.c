/* 문제 11 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 센다.
 * 상태는 (start, 남은 합 r = target - sum) 둘뿐이다.
 *   calls(s, r) = 1                                  (r == 0, s > N, 남은 수를 다 더해도 모자람)
 *               = 1 + sum_{num=s..min(N,r)} calls(num+1, r-num)
 * 안쪽 합을 G(s, r)이라 하면 G(s, r) = G(s+1, r) + calls(s+1, r-s)이다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void printU128(u128 x) {
    char buf[48];
    int i = 47;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(x % 10));
        x /= 10;
    } while (x > 0);
    fputs(buf + i, stdout);
}

static u128 add(u128 a, u128 b) {
    u128 c = a + b;
    if (c < a) {
        fprintf(stderr, "128비트 정수의 범위를 넘었습니다.\n");
        exit(1);
    }
    return c;
}

static void count(long long n, long long target, u128 *calls, u128 *sols) {
    *calls = 1;
    *sols = 0;
    if (target == 0) {
        *sols = 1;
        return;
    }
    /* 첫 호출이 곧바로 돌아오는 경우 */
    if (target < 0 || n < 1 || n * (n + 1) / 2 < target) return;

    size_t size = (size_t)target + 1;
    u128 *f = malloc(size * sizeof *f);  /* calls(s+1, r) */
    u128 *g = calloc(size, sizeof *g);   /* f의 안쪽 합 */
    u128 *w = calloc(size, sizeof *w);   /* 해의 수(s+1, r) */
    u128 *h = calloc(size, sizeof *h);   /* w의 안쪽 합 */
    if (!f || !g || !w || !h) {
        fprintf(stderr, "메모리가 모자랍니다.\n");
        exit(1);
    }
    /* s = n + 1: 모든 호출이 곧바로 돌아온다 */
    for (size_t r = 0; r < size; r++) f[r] = 1;
    w[0] = 1;

    for (long long s = n; s >= 1; s--) {
        long long rest = (s + n) * (n - s + 1) / 2;
        /* r을 큰 쪽부터 갱신하면 f[r - s]는 아직 s + 1의 값이다 */
        for (long long r = target; r >= 1; r--) {
            if (r >= s) {
                g[r] = add(g[r], f[r - s]);
                h[r] = add(h[r], w[r - s]);
            }
            if (rest < r) {
                f[r] = 1;
                w[r] = 0;
            } else {
                f[r] = add(1, g[r]);
                w[r] = h[r];
            }
        }
    }
    *calls = f[target];
    *sols = w[target];
    free(f);
    free(g);
    free(w);
    free(h);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        u128 calls, sols;
        count(n, target, &calls, &sols);
        printf("%lld %lld ", n, target);
        printU128(calls);
        putchar(' ');
        printU128(sols);
        putchar('\n');
    }
    return 0;
}
