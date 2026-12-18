#include <stdio.h>

/* 1 <= n <= 10^18, 1 <= k <= 1000. 생존자의 번호(1부터)를 돌려준다. */
static long long survivor(long long n, long long k)
{
    long long m = 1; /* 현재 인원 */
    long long r = 0; /* m명일 때 생존자의 위치(0부터) */

    if (k == 1)
        return n;

    while (m < n) {
        /* r + j*k <= (m + j) - 1 인 동안은 나머지 연산이 필요 없다. */
        long long s = (m - 1 - r) / (k - 1);

        if (s == 0) {
            m++;
            r = (r + k) % m;
        } else {
            if (s > n - m)
                s = n - m;
            m += s;
            r += s * k; /* 결과가 m보다 작으므로 넘치지 않는다. */
        }
    }
    return r + 1; /* 0부터 세던 위치를 출력할 때만 1을 더한다. */
}

int main(void)
{
    long long n, k;

    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", survivor(n, k));
    return 0;
}
