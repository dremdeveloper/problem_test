/* 요세푸스 문제의 생존자: O(K log N)
 * r(n) = n명일 때 생존자의 0부터 센 자리.  r(1) = 0, r(n+1) = (r(n) + K) mod (n+1)
 * 나머지 연산이 아무 일도 하지 않는 구간을 한꺼번에 건너뛴다. */
#include <stdio.h>

typedef unsigned long long u64;

static u64 survivor(u64 N, u64 K)
{
    u64 n = 1, r = 0;

    if (K == 1)
        return N;               /* 차례로 제외되므로 마지막 사람이 남는다 */

    while (n < N) {
        /* t번 늘려도 r + K*t <= n + t - 1 이면 나머지를 취할 일이 없다 */
        u64 t = (n - 1 - r) / (K - 1);
        if (t > N - n)
            t = N - n;
        r += K * t;             /* r + K*t < n + t <= N 이므로 넘치지 않는다 */
        n += t;

        if (n < N) {            /* 원을 한 바퀴 넘어가는 한 걸음 */
            n++;
            r = (r + K) % n;    /* r + K <= 10^18 + 1000 */
        }
    }
    return r + 1;               /* 출력할 때만 1을 더해 1번부터 센 번호로 바꾼다 */
}

int main(void)
{
    u64 N, K;

    while (scanf("%llu %llu", &N, &K) == 2)
        printf("%llu\n", survivor(N, K));
    return 0;
}
