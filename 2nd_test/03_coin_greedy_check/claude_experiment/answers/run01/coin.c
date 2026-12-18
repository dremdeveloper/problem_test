#include <stdio.h>

/* 큰 단위부터 최대한 쓰는 그리디의 동전 개수 */
static long long greedy_count(const long long *c, int n, long long w)
{
    long long cnt = 0;
    for (int i = 0; i < n && w > 0; i++) {
        cnt += w / c[i];
        w %= c[i];
    }
    return cnt;
}

/* 가장 작은 반례를 돌려준다. 없으면 0 */
static long long smallest_counterexample(const long long *c, int n)
{
    long long best = 0;

    for (int i = 1; i < n; i++) {
        /* c[i-1]-1원을 그리디로 거슬러 주면서 c[j]까지만 남긴다 */
        long long rem = c[i - 1] - 1;
        long long sum = 0, cnt = 0;

        for (int j = i; j < n; j++) {
            long long q = rem / c[j];
            rem -= q * c[j];
            sum += q * c[j];
            cnt += q;

            /* 마지막 동전 c[j]를 하나 더 얹은 것이 후보 */
            long long w = sum + c[j];
            if (best != 0 && w >= best)
                continue;
            if (cnt + 1 < greedy_count(c, n, w))
                best = w;
        }
    }
    return best;
}

int main(void)
{
    int n;

    while (scanf("%d", &n) == 1) {
        long long c[64];

        if (n < 1 || n > 64)
            return 1;
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1)
                return 1;
        printf("%lld\n", smallest_counterexample(c, n));
    }
    return 0;
}
