#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0-indexed: n명 중 마지막에 남는 사람의 번호(0 ~ n-1)를 반환 */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* 한 바퀴에 한 명도 못 빼는 경우: 기본 점화식 */
    if (k > n) return (josephus(n - 1, k) + k) % n;

    ll cnt = n / k;                 /* 이번 바퀴에 빠지는 사람 수 */
    ll res = josephus(n - cnt, k);  /* 남은 사람들로 이루어진 문제의 답 */

    res -= n % k;
    if (res < 0)
        res += n;                   /* 원 끝부분(나머지 구간)에 있던 사람 */
    else
        res += res / (k - 1);       /* 앞에서 빠진 사람 수만큼 번호를 밀어 줌 */

    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));   /* 10^18 */
    ll k = 3;

    ll ans = josephus(n, k) + 1;    /* 1번부터 세는 번호로 변환 */
    printf("%lld\n", ans);
    return 0;
}
