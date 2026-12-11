#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0-indexed: 0 ~ n-1 중 마지막에 남는 사람의 번호 */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;
    if (k > n) return (josephus(n - 1, k) + k) % n;

    ll cnt = n / k;                  /* 이번 바퀴에 제외되는 사람 수 */
    ll res = josephus(n - cnt, k);   /* 남은 사람들로 다시 푼 답 */

    res -= n % k;
    if (res < 0)
        res += n;                    /* 바퀴 끝쪽에 남은 사람 */
    else
        res += res / (k - 1);        /* 앞에서 지워진 사람만큼 번호 보정 */
    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));    /* 10^18 */
    ll k = 3;

    printf("%lld\n", josephus(n, k) + 1);  /* 1번부터 세는 번호로 출력 */
    return 0;
}
