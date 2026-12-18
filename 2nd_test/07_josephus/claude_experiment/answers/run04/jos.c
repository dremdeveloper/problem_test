#include <stdio.h>

typedef unsigned long long u64;

/*
 * r: i명일 때 생존자의 0부터 세는 번호
 * 점화식 r(i+1) = (r(i) + k) % (i+1) 에서 나머지 연산이 필요 없는 구간을
 * 한꺼번에 건너뛴다.
 */
static u64 josephus(u64 n, u64 k)
{
    u64 i = 1, r = 0;

    if (k == 1)
        return n;

    while (i < n) {
        /* r + m*k <= (i + m) - 1 을 만족하는 가장 큰 m */
        u64 m = (i - 1 - r) / (k - 1);

        if (m > n - i)
            m = n - i;
        r += m * k;             /* 결과가 i + m <= n 보다 작으므로 넘치지 않는다 */
        i += m;

        if (i < n) {            /* 원을 넘어가는 한 번은 나머지로 처리 */
            i++;
            r = (r + k) % i;
        }
    }
    return r + 1;               /* 출력할 때만 1부터 세는 번호로 바꾼다 */
}

int main(void)
{
    u64 n, k;

    while (scanf("%llu %llu", &n, &k) == 2)
        printf("%llu\n", josephus(n, k));
    return 0;
}
