#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0-indexed 요세푸스: n명, k번째마다 제거, 마지막 생존자 위치 반환 */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* n < k 이면 한 바퀴에 한 명도 한꺼번에 못 빼므로 기본 점화식 */
    if (k > n) {
        return (josephus(n - 1, k) + k) % n;
    }

    ll cnt = n / k;                 /* 이번 바퀴에 제거되는 사람 수 */
    ll res = josephus(n - cnt, k);  /* 남은 사람들 기준 답 */

    res -= n % k;                   /* 다음 시작 위치에 맞춰 이동 */
    if (res < 0) {
        res += n;                   /* 끝부분 (제거되지 않은 꼬리) */
    } else {
        res += res / (k - 1);       /* 앞에서 빠진 사람 수만큼 보정 */
    }
    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));   /* 10^18 */
    ll k = 3;

    ll ans = josephus(n, k) + 1;    /* 1번부터 번호를 매기므로 +1 */
    printf("%lld\n", ans);
    return 0;
}
