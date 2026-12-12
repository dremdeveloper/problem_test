/*
 * 문제 03 답안 프로그램: 동전 체계마다 그리디가 틀리는 가장 작은 금액을 출력합니다.
 * 피어슨(Pearson)의 O(n³) 방법을 씁니다(coin_check.c의 pearson_first_counterexample( )와 같은 방법).
 *
 * 입력: 첫 줄에 체계 수 T, 다음 T줄에 "n c1 c2 ... cn"(동전 n종류, 순서는 상관없고 1원이 반드시 있음)
 * 출력: 체계마다 한 줄. 그리디가 틀리는 가장 작은 금액, 그런 금액이 없으면 "없음"
 * 실행: ./coin_answer < ../check/in03.txt > 내_답.txt && diff 내_답.txt ../check/ans03.txt
 */
#include <stdio.h>
#include <stdlib.h>

typedef long long ll;
static int n;
static ll coin[64];

static ll greedy_count(ll amount)
{
    ll count = 0;
    for (int i = 0; i < n; i++) { count += amount / coin[i]; amount %= coin[i]; }
    return count;
}

static ll pearson_first_counterexample(void)
{
    ll best = -1, G[64];
    for (int i = 1; i < n; i++) {
        ll w = coin[i - 1] - 1;
        for (int k = 0; k < n; k++) { G[k] = w / coin[k]; w %= coin[k]; }
        for (int j = i; j < n; j++) {
            ll value = 0, count = 0;
            for (int k = 0; k < j; k++) { value += G[k] * coin[k]; count += G[k]; }
            value += (G[j] + 1) * coin[j];
            count += G[j] + 1;
            if (greedy_count(value) > count && (best < 0 || value < best)) best = value;
        }
    }
    return best;
}

static int desc(const void *a, const void *b)
{
    ll x = *(const ll *)a, y = *(const ll *)b;
    return (x < y) - (x > y);
}

int main(void)
{
    int T;
    if (scanf("%d", &T) != 1) return 1;
    while (T--) {
        if (scanf("%d", &n) != 1 || n < 1 || n > 50) return 1;
        for (int i = 0; i < n; i++) if (scanf("%lld", &coin[i]) != 1) return 1;
        qsort(coin, n, sizeof coin[0], desc);
        int m = 1;                               /* 같은 동전이 두 번 적혀 있으면 하나로 칩니다 */
        for (int i = 1; i < n; i++) if (coin[i] != coin[m - 1]) coin[m++] = coin[i];
        n = m;
        ll ans = pearson_first_counterexample();
        if (ans < 0) printf("없음\n"); else printf("%lld\n", ans);
    }
    return 0;
}
