/* 그리디가 최소 개수를 놓치는 첫 금액 찾기 (Pearson의 O(n^3) 판별법)
 * 컴파일: gcc -O2 -std=gnu11 coin.c -o coin
 * 실행:   ./coin < in03.txt      줄마다 최소 반례 금액 또는 0
 *         ./coin test            작은 체계 4096개를 동적 계획법과 대조
 */
#include <stdio.h>
#include <string.h>

#define MAXN 64

/* 큰 동전부터 최대한 쓸 때의 동전 개수 */
static long long greedy_count(const long long *c, int n, long long x)
{
    long long cnt = 0;
    for (int i = 0; i < n && x > 0; i++) {
        cnt += x / c[i];
        x %= c[i];
    }
    return cnt;
}

/* c[0] > c[1] > ... > c[n-1] = 1 */
static long long first_counterexample(const long long *c, int n)
{
    long long best = 0;
    for (int i = 1; i < n; i++) {
        long long rest = c[i - 1] - 1;   /* 바로 위 단위보다 1원 작은 금액 */
        long long sum = 0, cnt = 0;      /* 그 금액을 그리디로 c[i..j]까지 낸 몫 */
        for (int j = i; j < n; j++) {
            long long k = rest / c[j];
            rest -= k * c[j];
            sum += k * c[j];
            cnt += k;
            long long w = sum + c[j];    /* c[j]를 하나 더 얹은 후보 금액 */
            if (greedy_count(c, n, w) > cnt + 1 && (best == 0 || w < best))
                best = w;
        }
    }
    return best;
}

/* {2,...,13}의 모든 부분집합에 1원을 더한 체계 4096개를 표로 확인 */
static int self_test(void)
{
    enum { LIMIT = 100 };
    int bad = 0;
    for (int mask = 0; mask < 4096; mask++) {
        long long c[MAXN];
        int n = 0;
        for (int v = 13; v >= 2; v--)
            if ((mask >> (v - 2)) & 1)
                c[n++] = v;
        c[n++] = 1;

        int dp[LIMIT + 1];
        long long expect = 0;
        dp[0] = 0;
        for (int x = 1; x <= LIMIT && expect == 0; x++) {
            dp[x] = x;
            for (int i = 0; i < n; i++)
                if (c[i] <= x && dp[x - c[i]] + 1 < dp[x])
                    dp[x] = dp[x - c[i]] + 1;
            if (greedy_count(c, n, x) > dp[x])
                expect = x;
        }
        long long got = first_counterexample(c, n);
        if (got != expect) {
            bad++;
            printf("mismatch mask=%d expect=%lld got=%lld\n", mask, expect, got);
        }
    }
    printf("checked 4096 systems, mismatch %d\n", bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "test") == 0)
        return self_test();

    int n;
    while (scanf("%d", &n) == 1) {
        long long c[MAXN];
        if (n < 1 || n > MAXN)
            return 1;
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1)
                return 1;
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
