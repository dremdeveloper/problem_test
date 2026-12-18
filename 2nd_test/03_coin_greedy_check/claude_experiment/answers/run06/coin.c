/* 그리디가 최소 개수를 놓치는 첫 금액 찾기
 * 컴파일: gcc -O2 -std=gnu11 coin.c -o coin
 * 사용:   ./coin < in03.txt      한 줄에 하나씩 첫 반례(없으면 0)
 *         ./coin stress 500      작은 체계 500개를 동적 계획법과 대조
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef long long ll;
#define MAXN 50

static ll greedy_count(const ll *c, int n, ll w)
{
    ll k = 0;
    for (int i = 0; i < n && w > 0; i++) {
        k += w / c[i];
        w %= c[i];
    }
    return k;
}

/* c는 내림차순이고 c[n-1] == 1 */
static ll first_counterexample(const ll *c, int n)
{
    ll best = 0;
    for (int i = 1; i < n; i++) {
        ll rem = c[i - 1] - 1;      /* 바로 위 단위보다 1 작은 금액을 그리디로 나눈다 */
        ll sum = 0, cnt = 0;        /* c[i..j]까지 쓴 금액과 개수 */
        for (int j = i; j < n; j++) {
            ll q = rem / c[j];
            rem %= c[j];
            sum += q * c[j];
            cnt += q;
            ll w = sum + c[j];      /* j번 동전만 하나 더, 그 아래는 0개 */
            if ((best == 0 || w < best) && greedy_count(c, n, w) > cnt + 1)
                best = w;
        }
    }
    return best;
}

/* 2*c[0]까지 동적 계획법으로 직접 찾는다(작은 체계 전용) */
static ll brute(const ll *c, int n)
{
    int lim = (int)(2 * c[0]);
    int *dp = malloc(sizeof(int) * (size_t)(lim + 1));
    ll ans = 0;
    if (!dp) exit(1);
    dp[0] = 0;
    for (int w = 1; w <= lim; w++) {
        dp[w] = w;
        for (int i = 0; i < n; i++)
            if (c[i] <= w && dp[w - c[i]] + 1 < dp[w])
                dp[w] = dp[w - c[i]] + 1;
        if (greedy_count(c, n, w) > dp[w]) {
            ans = w;
            break;
        }
    }
    free(dp);
    return ans;
}

static int stress(int cases)
{
    int bad = 0;
    srand(1);
    for (int t = 0; t < cases; t++) {
        char used[101] = {0};
        int top = 2 + rand() % 99, want = rand() % 7, n = 0;
        ll c[MAXN];
        used[1] = 1;
        for (int k = 0; k < want; k++) used[1 + rand() % top] = 1;
        for (int v = 100; v >= 1; v--) if (used[v]) c[n++] = v;
        ll a = first_counterexample(c, n), b = brute(c, n);
        if (a != b) {
            bad++;
            printf("다름: 빠른 판별 %lld, 전수 %lld, 체계", a, b);
            for (int i = 0; i < n; i++) printf(" %lld", c[i]);
            printf("\n");
        }
    }
    printf("%d개 가운데 어긋난 체계 %d개\n", cases, bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "stress") == 0)
        return stress(argc >= 3 ? atoi(argv[2]) : 500);

    int n;
    ll c[MAXN];
    while (scanf("%d", &n) == 1) {
        if (n < 1 || n > MAXN) return 1;
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1) return 1;
        printf("%lld\n", first_counterexample(c, n));
    }
    return 0;
}
