#include <stdio.h>

typedef unsigned long long u64;

/* 1 <= N <= 10^18, 1 <= K <= 1000. 반환값은 1부터 세는 생존자 번호 */
static u64 josephus(u64 N, u64 K)
{
    u64 n = 1;  /* 현재 원의 크기 */
    u64 r = 0;  /* 크기 n인 원의 생존자 (0부터 세는 번호) */

    if (K == 1)
        return N;

    while (n < N) {
        /* r + K*m < n + m 인 가장 큰 m. 여기까지는 나머지 연산이 필요 없다. */
        u64 m = (n - 1 - r) / (K - 1);
        u64 s = m + 1;          /* 처음으로 한 바퀴를 넘는 단계까지 묶는다 */

        if (s > N - n)
            s = N - n;
        /* r + K*m < n + m <= N 이므로 r + K*s < 10^18 + 1000 */
        r = (r + K * s) % (n + s);
        n += s;
    }
    return r + 1;               /* 출력할 때 한 번만 1을 더한다 */
}

int main(void)
{
    u64 N, K;

    while (scanf("%llu %llu", &N, &K) == 2)
        printf("%llu\n", josephus(N, K));
    return 0;
}
