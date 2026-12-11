#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0-indexed: n명, K번째마다 제외할 때 마지막 생존자의 번호(0부터) */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    if (k > n) {
        /* 한 바퀴에 한 명도 다 못 빼는 경우는 기본 점화식 */
        return (josephus(n - 1, k) + k) % n;
    }

    ll cnt = n / k;                 /* 이번 바퀴에 제외되는 인원 */
    ll res = josephus(n - cnt, k);  /* 남은 인원으로 다시 풀기 */

    res -= n % k;                   /* 시작 위치 보정 */
    if (res < 0)
        res += n;                   /* 꼬리 부분에 있던 사람 */
    else
        res += res / (k - 1);       /* 제외된 자리 건너뛰기 */

    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));   /* 10^18 */
    ll k = 3;

    ll ans = josephus(n, k) + 1;    /* 1번부터 시작하므로 +1 */
    printf("%lld\n", ans);
    return 0;
}
