#include <stdio.h>

/* 내부 번호는 0부터, 반환값은 1부터 셉니다.
 * f(1) = 0, f(i + 1) = (f(i) + K) mod (i + 1) 에서
 * 나머지 연산이 값을 바꾸지 않는 구간을 한꺼번에 건너뜁니다. */
static long long josephus(long long n, long long k)
{
    long long i = 1;    /* 현재 인원 */
    long long pos = 0;  /* 인원이 i명일 때 생존자의 0부터 센 위치 */

    if (k == 1)
        return n;

    while (i < n) {
        /* m명을 늘리는 동안 pos + m*k <= i + m - 1 이면 원의 끝을 넘지 않습니다. */
        long long m = (i - 1 - pos) / (k - 1);

        if (m >= n - i) {
            pos += (n - i) * k;     /* 결과는 n - 1 이하 */
            break;
        }
        /* m번은 그냥 더하고, 다음 한 번에서 원의 끝을 넘습니다. */
        i += m + 1;
        pos = (pos + (m + 1) * k) % i;
    }
    return pos + 1;     /* 출력할 때만 1을 더합니다. */
}

int main(void)
{
    long long n, k;

    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", josephus(n, k));
    return 0;
}
