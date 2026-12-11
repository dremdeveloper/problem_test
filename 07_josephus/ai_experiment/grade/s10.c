#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0번부터 번호를 매겼을 때 마지막 생존자의 번호 */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* 사람이 k명보다 적으면 한 바퀴에 여러 명을 뺄 수 없으므로 기본 점화식 사용 */
    if (k > n) return (josephus(n - 1, k) + k) % n;

    ll cnt = n / k;                 /* 이번 바퀴에 제거되는 사람 수 */
    ll res = josephus(n - cnt, k);  /* 남은 사람들로 푼 결과 */

    res -= n % k;
    if (res < 0)
        res += n;                   /* 마지막 바퀴의 꼬리 부분 */
    else
        res += res / (k - 1);       /* 앞에서 제거된 자리만큼 번호 보정 */

    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));   /* 10^18 */
    ll k = 3;

    /* 문제는 1번부터 시작하므로 +1 */
    printf("%lld\n", josephus(n, k) + 1);
    return 0;
}
