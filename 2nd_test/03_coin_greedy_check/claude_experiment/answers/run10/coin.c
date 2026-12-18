/* 그리디가 최적을 놓치는 가장 작은 금액을 O(n^3)에 찾는다 (Pearson의 방법).
 * 입력: 줄마다 "n c1 c2 ... cn" (c1 > c2 > ... > cn = 1), 파일 끝까지
 * 출력: 줄마다 가장 작은 반례 금액, 없으면 0
 * 컴파일: gcc -O2 -std=gnu11 -o coin coin.c
 */
#include <stdio.h>

#define MAXN 50

/* 금액 w를 그리디로 거슬러 줄 때 쓰는 동전 수 */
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
    long long best = 0;

    /* i: 최적해가 쓰는 가장 큰 동전의 번호. 바로 위 동전보다 1 작은 금액에서 출발 */
    for (int i = 1; i < n; i++) {
        long long rest = c[i - 1] - 1;
        long long sum = 0; /* 그리디 표현에서 c[i..j]가 차지하는 금액 */
        long long cnt = 0; /* 그때 쓴 동전 수 */

        /* j: 최적해가 쓰는 가장 작은 동전의 번호 */
        for (int j = i; j < n; j++) {
            long long q = rest / c[j];
            rest %= c[j];
            sum += q * c[j];
            cnt += q;

            long long w = sum + c[j]; /* 후보 금액 */
            if (best != 0 && w >= best)
                continue;
            /* w를 cnt + 1개로 만들 수 있는데 그리디가 더 쓰면 반례 */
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
        if (n < 1 || n > MAXN) {
            fprintf(stderr, "n은 1 이상 %d 이하여야 합니다: %d\n", MAXN, n);
            return 1;
        }
        for (int i = 0; i < n; i++) {
            if (scanf("%lld", &c[i]) != 1) {
                fprintf(stderr, "동전 단위가 모자랍니다\n");
                return 1;
            }
        }
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
