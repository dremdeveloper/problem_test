#include <stdio.h>

typedef unsigned long long u64;

/* 1번부터 n번까지 앉아 k번째를 제외할 때 마지막에 남는 번호(1부터). */
static u64 survivor(u64 n, u64 k)
{
    u64 size = 1; /* 현재 원의 사람 수 */
    u64 pos = 0;  /* size명일 때 생존자의 위치(0부터) */

    if (k == 1)
        return n;

    while (size < n) {
        /* pos + k*m <= (size + m) - 1 인 동안은 나머지 연산이 필요 없다. */
        u64 m = (size - 1 - pos) / (k - 1);

        if (m > n - size)
            m = n - size;
        pos += k * m;
        size += m;

        /* 원의 끝을 넘어가는 한 걸음은 원래 점화식으로 처리한다. */
        if (size < n) {
            size++;
            pos = (pos + k) % size;
        }
    }
    return pos + 1; /* 0부터 센 위치를 번호로 바꾸는 곳은 여기뿐이다. */
}

int main(void)
{
    u64 n, k;

    while (scanf("%llu %llu", &n, &k) == 2)
        printf("%llu\n", survivor(n, k));
    return 0;
}
