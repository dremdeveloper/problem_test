#include <stdlib.h>
#include <stdio.h>

/* n명, k번째 제외, 0번부터 센 생존자 번호를 반환 */
long long josephus(long long n, long long k)
{
    if (n == 1)
        return 0;
    if (k == 1)
        return n - 1;

    /* k가 n보다 크면 한 바퀴에 한 명도 못 빼므로 일반 점화식 사용 */
    if (k > n)
        return (josephus(n - 1, k) + k) % n;

    long long cnt = n / k;               /* 이번 바퀴에 제외되는 사람 수 */
    long long res = josephus(n - cnt, k); /* 남은 사람들끼리의 답 */

    res -= n % k;
    if (res < 0)
        res += n;                 /* 바퀴 끝부분(마지막 제외 이후)에 있는 경우 */
    else
        res += res / (k - 1);     /* 앞에서 빠진 사람 수만큼 번호를 밀어 줌 */

    return res;
}

int main(void)
{
    long long n = atoll(getenv("NN")); /* 10^18 */
    long long k = 3;

    long long ans = josephus(n, k) + 1;  /* 1번부터 세는 번호로 변환 */
    printf("%lld\n", ans);
    return 0;
}
