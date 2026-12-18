/* 줄마다 "n c1 c2 ... cn"(큰 순서)을 읽어 그리디의 최소 반례 금액 또는 0을 출력한다.
   Pearson의 O(n^3) 판별법. gcc -O2 -std=gnu11 coin.c -o coin */
#include <stdio.h>

#define MAXN 64

/* 금액 w를 그리디로 거슬러 줄 때의 동전 개수 */
static long long greedy_count(const long long *c, int n, long long w)
{
    long long cnt = 0;
    for (int i = 0; i < n && w > 0; i++) {
        cnt += w / c[i];
        w %= c[i];
    }
    return cnt;
}

static long long first_counterexample(const long long *c, int n)
{
    long long best = 0;

    /* i: 최적해가 쓰는 가장 큰 동전, j: 최적해가 쓰는 가장 작은 동전 */
    for (int i = 1; i < n; i++) {
        long long rest = c[i - 1] - 1; /* c[i-1]-1을 그리디로 나눈다 */
        long long sum = 0;             /* c[i..j]까지 쓴 금액 */
        long long cnt = 0;             /* c[i..j]까지 쓴 개수 */
        for (int j = i; j < n; j++) {
            long long q = rest / c[j];
            rest %= c[j];
            sum += q * c[j];
            cnt += q;

            long long w = sum + c[j];  /* c[j]를 하나 더 쓴 후보 금액 */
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
    long long c[MAXN];

    while (scanf("%d", &n) == 1) {
        if (n < 1 || n > MAXN) {
            fprintf(stderr, "bad n: %d\n", n);
            return 1;
        }
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1)
                return 1;
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
