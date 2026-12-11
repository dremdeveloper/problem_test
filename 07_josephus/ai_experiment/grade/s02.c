#include <stdlib.h>
#include <stdio.h>

/* n명, k번째 제외일 때 마지막 생존자의 번호(0부터 시작) */
long long josephus(long long n, long long k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* k가 n보다 크면 한 명씩 처리 */
    if (k > n) return (josephus(n - 1, k) + k) % n;

    long long cnt = n / k;                 /* 이번 바퀴에 제외되는 인원 */
    long long res = josephus(n - cnt, k);  /* 남은 인원으로 푼 답 */

    res -= n % k;                          /* 마지막 제외자 뒤의 사람들만큼 당김 */
    if (res < 0)
        res += n;                          /* 원의 앞쪽으로 넘어감 */
    else
        res += res / (k - 1);              /* 앞에서 제외된 사람 수만큼 밀어 줌 */

    return res;
}

int main(void) {
    long long n = atoll(getenv("NN"));   /* 10^18 */
    long long k = 3;

    long long ans = josephus(n, k) + 1;    /* 1번부터 시작하는 번호로 변환 */
    printf("%lld\n", ans);
    return 0;
}
