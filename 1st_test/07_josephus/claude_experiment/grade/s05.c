#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0번부터 번호를 매겼을 때 마지막에 남는 사람의 번호를 반환 */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;
    if (k > n) return (josephus(n - 1, k) + k) % n;

    ll cnt = n / k;               /* 이번 바퀴에서 제외되는 사람 수 */
    ll res = josephus(n - cnt, k);

    res -= n % k;
    if (res < 0) {
        res += n;                 /* 바퀴 끝의 꼬리 구간에 있는 사람 */
    } else {
        res += res / (k - 1);     /* 제외된 사람만큼 번호를 밀어 줌 */
    }
    return res;
}

int main(void) {
    ll n = atoll(getenv("NN")); /* 10^18 */
    ll k = 3;

    printf("%lld\n", josephus(n, k) + 1); /* 1번부터 매긴 번호로 출력 */
    return 0;
}
