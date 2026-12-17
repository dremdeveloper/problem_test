#include <stdlib.h>
#include <stdio.h>

/* 0번부터 번호를 매겼을 때 마지막에 남는 사람의 번호 */
long long josephus(long long n, long long k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;

    /* n이 k보다 작으면 한 바퀴에 한 명도 다 못 지우므로 기본 점화식 사용 */
    if (k > n) return (josephus(n - 1, k) + k) % n;

    long long cnt = n / k;                 /* 이번 바퀴에 제거되는 사람 수 */
    long long res = josephus(n - cnt, k);  /* 남은 사람들끼리의 답 */

    res -= n % k;                          /* 시작 위치 보정 */
    if (res < 0)
        res += n;                          /* 원형이므로 한 바퀴 돌려 줌 */
    else
        res += res / (k - 1);              /* 제거된 자리만큼 번호를 밀어 줌 */

    return res;
}

int main(void) {
    long long n = atoll(getenv("NN"));   /* 10^18 */
    long long k = 3;

    /* 문제는 1번부터 시작하므로 +1 */
    printf("%lld\n", josephus(n, k) + 1);
    return 0;
}
