/* 그리디가 최적해를 놓치는 가장 작은 금액 찾기 (Pearson의 후보 방식, O(n^3))
 * 컴파일: gcc -O2 -std=gnu11 coin.c -o coin
 * 실행:   ./coin < in03.txt > out03.txt
 * 자체 점검: ./coin -t   (작은 체계를 동적 계획법과 대조) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 64

/* 큰 동전부터 최대한 쓸 때의 동전 개수 */
static long long greedy_count(int n, const long long *c, long long w)
{
    long long cnt = 0;
    for (int i = 0; i < n && w > 0; i++) {
        cnt += w / c[i];
        w %= c[i];
    }
    return cnt;
}

/* c[0] > c[1] > ... > c[n-1] = 1. 가장 작은 반례, 없으면 0 */
static long long first_counterexample(int n, const long long *c)
{
    long long best = 0;
    for (int i = 1; i < n; i++) {
        long long rem = c[i - 1] - 1; /* 이 금액을 그리디로 거슬러 준다 */
        long long sum = 0, cnt = 0;   /* i..j-1번 동전의 금액 합과 개수 */
        for (int j = i; j < n; j++) {
            long long q = rem / c[j];
            rem %= c[j];
            /* j번 동전만 하나 더 쓰고 그 뒤 동전은 버린 것이 후보 */
            long long cand = sum + (q + 1) * c[j];
            long long cand_cnt = cnt + q + 1;
            if ((best == 0 || cand < best) && greedy_count(n, c, cand) > cand_cnt)
                best = cand;
            sum += q * c[j];
            cnt += q;
        }
    }
    return best;
}

/* 작은 체계용: 금액을 1원씩 올리며 동적 계획법과 비교 */
static long long brute(int n, const long long *c)
{
    static int dp[1024];
    int limit = (int)(3 * c[0]); /* 이론상 c1 + c2 미만이면 충분하지만 넉넉히 */
    dp[0] = 0;
    for (int w = 1; w <= limit; w++) {
        dp[w] = w;
        for (int i = 0; i < n; i++)
            if (c[i] <= w && dp[w - c[i]] + 1 < dp[w])
                dp[w] = dp[w - c[i]] + 1;
        if (greedy_count(n, c, w) > dp[w])
            return w;
    }
    return 0;
}

static int self_test(void)
{
    int bad = 0, zero = 0, total = 20000;
    srand(20240315);
    for (int t = 0; t < total; t++) {
        char used[64] = {0};
        long long c[MAXN];
        int n = 0, want = rand() % 6, top = 2 + rand() % 50;
        used[1] = 1;
        for (int k = 0; k < want; k++)
            used[2 + rand() % (top - 1)] = 1;
        for (int v = 63; v >= 1; v--)
            if (used[v])
                c[n++] = v;
        long long a = first_counterexample(n, c), b = brute(n, c);
        if (b == 0)
            zero++;
        if (a != b) {
            bad++;
            printf("불일치: 후보 방식 %lld, 동적 계획법 %lld, 동전", a, b);
            for (int k = 0; k < n; k++)
                printf(" %lld", c[k]);
            printf("\n");
        }
    }
    printf("체계 %d개(반례 없음 %d개), 불일치 %d개\n", total, zero, bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "-t") == 0)
        return self_test();

    int n;
    while (scanf("%d", &n) == 1) {
        long long c[MAXN];
        if (n < 1 || n > MAXN) {
            fprintf(stderr, "동전 종류 수가 범위를 벗어났습니다: %d\n", n);
            return 1;
        }
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1) {
                fprintf(stderr, "동전 단위가 모자랍니다\n");
                return 1;
            }
        printf("%lld\n", first_counterexample(n, c));
    }
    return 0;
}
