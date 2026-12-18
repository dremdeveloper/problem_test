#include <stdio.h>

#define MAXN 64

/* 금액 x를 큰 동전부터 거슬러 줄 때의 동전 개수 */
static long long greedy_count(const long long *c, int n, long long x)
{
    long long cnt = 0;
    for (int i = 0; i < n && x > 0; i++) {
        cnt += x / c[i];
        x %= c[i];
    }
    return cnt;
}

/* 그리디가 최적해를 놓치는 가장 작은 금액. 없으면 0 */
static long long first_counterexample(const long long *c, int n)
{
    long long best = 0;

    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1원을 그리디로 거슬러 주면서 앞부분만 잘라 쓴다 */
        long long rem = c[i - 1] - 1;
        long long val = 0;   /* c[i..j]까지 쓴 금액 */
        long long cnt = 0;   /* c[i..j]까지 쓴 개수 */

        for (int j = i; j < n; j++) {
            long long q = rem / c[j];
            val += q * c[j];
            cnt += q;
            rem %= c[j];

            /* 후보: c[j]를 하나 더 쓴 금액, 이때 cnt + 1개로 만들 수 있다 */
            long long w = val + c[j];
            if (best != 0 && w >= best)
                continue;
            if (greedy_count(c, n, w) > cnt + 1)
                best = w;
        }
    }
    return best;
}

int main(void)
{
    int n;
    long long c[MAXN];

    while (scanf("%d", &n) == 1) {
        if (n < 1 || n > 50) {
            fprintf(stderr, "bad n: %d\n", n);
            return 1;
        }
        for (int i = 0; i < n; i++) {
            if (scanf("%lld", &c[i]) != 1) {
                fprintf(stderr, "bad input\n");
                return 1;
            }
        }
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
