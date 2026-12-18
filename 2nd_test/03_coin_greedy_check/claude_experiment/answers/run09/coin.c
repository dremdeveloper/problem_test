/* 동전 체계마다 그리디가 최소 개수를 놓치는 가장 작은 금액을 출력한다. 없으면 0.
 * 후보는 n(n-1)/2개뿐이고, 후보마다 그리디를 O(n)에 돌려 전체 O(n^3)이다. */
#include <stdio.h>

typedef long long ll;

static ll greedy_count(const ll *c, int n, ll x) {
    ll cnt = 0;
    for (int i = 0; i < n; i++) {
        cnt += x / c[i];
        x %= c[i];
    }
    return cnt;
}

static ll first_failure(const ll *c, int n) {
    ll best = 0;
    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1을 그리디로 거슬러 주면서 앞부분(i..j)까지만 쓰고,
         * 마지막으로 쓴 동전 c[j]를 하나 더한 금액이 후보가 된다. */
        ll rem = c[i - 1] - 1;
        ll value = 0, cnt = 0;
        for (int j = i; j < n; j++) {
            ll q = rem / c[j];
            rem %= c[j];
            value += q * c[j];
            cnt += q;
            ll w = value + c[j];
            if ((best == 0 || w < best) && cnt + 1 < greedy_count(c, n, w))
                best = w;
        }
    }
    return best;
}

int main(void) {
    int n;
    ll c[64];
    while (scanf("%d", &n) == 1) {
        if (n < 1 || n > 50) return 1;
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1) return 1;
        printf("%lld\n", first_failure(c, n));
    }
    return 0;
}
