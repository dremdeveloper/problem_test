#include <stdio.h>

/* 한 바퀴에 제외되는 사람을 한꺼번에 처리하는 요세푸스. O(K log N)
 * 내부 번호는 0부터 세고, 출력할 때만 1을 더한다. */

#define MAX_LAPS (1 << 17)      /* K = 1000, N = 10^18에서 약 3만 5천 바퀴 */

static long long size_at[MAX_LAPS];

static long long survivor(long long n, long long k)
{
    long long r = 0;
    int laps = 0;

    if (k == 1)
        return n - 1;

    /* 내려가기: 한 바퀴마다 n / k명이 빠진다 */
    while (n >= k) {
        size_at[laps++] = n;
        n -= n / k;
    }

    /* n < k이면 한 명씩 제외하는 점화식 */
    for (long long i = 2; i <= n; i++)
        r = (r + k) % i;

    /* 올라오기: 바퀴 뒤의 번호를 바퀴 앞의 번호로 되돌린다 */
    while (laps > 0) {
        long long m = size_at[--laps];
        r -= m % k;
        if (r < 0)
            r += m;             /* 바퀴 끝에 세다 만 m % k명 */
        else
            r += r / (k - 1);   /* k - 1명마다 제외된 한 명을 건너뛴다 */
    }
    return r;
}

int main(void)
{
    long long n, k;

    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", survivor(n, k) + 1);
    return 0;
}
