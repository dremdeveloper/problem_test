#include <stdio.h>

/* 내부 인덱스는 0부터 센다. f(1) = 0, f(n) = (f(n-1) + k) % n
 * 나머지 연산이 값을 바꾸지 않는 구간은 한꺼번에 건너뛴다. */
static long long survivor(long long N, long long K)
{
    long long n = 1; /* 지금 답을 아는 인원 */
    long long g = 0; /* n명일 때 생존자의 0부터 센 번호 */

    if (K == 1)
        return N;

    for (;;) {
        /* g + m*K < n + m 을 만족하는 가장 큰 m. 이 동안은 나머지 연산이 필요 없다. */
        long long m = (n - g - 1) / (K - 1);

        if (n + m >= N)
            return g + (N - n) * K + 1; /* 출력할 때만 1을 더한다 */

        n += m;
        g += m * K; /* 이 값은 n보다 작다 */

        /* 다음 한 명을 늘릴 때는 반드시 원의 끝을 넘어간다 */
        n += 1;
        g = (g + K) % n;
    }
}

int main(void)
{
    long long N, K;

    while (scanf("%lld %lld", &N, &K) == 2)
        printf("%lld\n", survivor(N, K));
    return 0;
}
