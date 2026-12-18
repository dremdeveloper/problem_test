/* 그리디 동전 체계 판별: 줄마다 가장 작은 반례 금액, 없으면 0을 출력한다.
 * 후보는 동전 번호 쌍 (i, j)마다 하나뿐이다. 시간 O(n^3), 표를 만들지 않는다.
 * gcc -O2 -std=gnu11 -o coin coin.c
 */
#include <stdio.h>

#define MAXN 64

/* 금액 w를 그리디로 거슬러 줄 때의 동전 개수. c는 큰 순서이고 c[n-1] == 1 */
static long long greedy_count(const long long *c, int n, long long w)
{
    long long cnt = 0;
    for (int k = 0; k < n && w > 0; k++) {
        cnt += w / c[k];
        w %= c[k];
    }
    return cnt;
}

static long long first_counterexample(const long long *c, int n)
{
    long long best = 0; /* 0: 아직 반례 없음 */

    /* i: 최적해가 쓰는 가장 큰 동전, j: 최적해가 쓰는 가장 작은 동전 */
    for (int i = 1; i < n; i++) {
        long long rest = c[i - 1] - 1; /* 그리디로 거슬러 줄 금액 */
        long long sum = 0;             /* i..j번 동전으로 이미 준 금액 */
        long long cnt = 0;             /* 그때 쓴 동전 수 */

        for (int j = i; j < n; j++) {
            long long q = rest / c[j];
            rest -= q * c[j];
            sum += q * c[j];
            cnt += q;

            long long w = sum + c[j]; /* j번 동전을 하나 더 */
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
        if (n < 1 || n > MAXN)
            return 1;
        for (int k = 0; k < n; k++)
            if (scanf("%lld", &c[k]) != 1)
                return 1;
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
