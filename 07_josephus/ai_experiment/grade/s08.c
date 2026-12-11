#include <stdlib.h>
#include <stdio.h>

typedef long long ll;

/* 0-indexed: n명, k번째마다 제거할 때 마지막 생존자의 번호(0부터) */
ll josephus(ll n, ll k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* k가 n보다 크면 한 바퀴에 한 명도 못 빼므로 기본 점화식 사용 */
    if (k > n) return (josephus(n - 1, k) + k) % n;

    ll cnt = n / k;                  /* 이번 바퀴에 제거되는 사람 수 */
    ll res = josephus(n - cnt, k);   /* 남은 사람들로 푼 결과 */

    res -= n % k;                    /* 새 시작점 기준 번호를 되돌리기 */
    if (res < 0)
        res += n;                    /* 바퀴 끝 꼬리 부분에 있던 사람 */
    else
        res += res / (k - 1);        /* 제거된 사람 자리만큼 밀어 주기 */

    return res;
}

int main(void) {
    ll n = atoll(getenv("NN"));    /* 10^18 */
    ll k = 3;

    /* 입력으로 받고 싶다면 아래 주석을 풀어서 쓰세요 */
    /* scanf("%lld %lld", &n, &k); */

    printf("%lld\n", josephus(n, k) + 1);   /* 1번부터 매긴 번호로 출력 */
    return 0;
}
