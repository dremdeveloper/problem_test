#include <stdio.h>

/* 한 바퀴씩 줄어든 인원을 적어 두는 칸.
   n >= K인 동안 n - (K-1)이 한 바퀴마다 (1 - 1/K)배 이하가 되므로
   바퀴 수는 K * ln(N) + 1 이하, 즉 N = 10^18, K = 1000에서 약 41,448 이하이다. */
#define MAX_ROUND 50000

static long long people[MAX_ROUND];

/* 생존자의 원래 번호(1부터)를 돌려준다. 안에서는 0부터 센다. */
static long long survivor(long long n, long long k)
{
    int rounds = 0;
    long long r, m;

    if (k == 1)
        return n;

    /* 1. 한 바퀴에 n / k명씩 한꺼번에 제외하며 인원을 줄인다. */
    while (n >= k) {
        people[rounds++] = n;
        n -= n / k;
    }

    /* 2. 남은 인원이 K보다 적으면 O(N) 점화식으로 구한다. */
    r = 0;
    for (m = 2; m <= n; m++)
        r = (r + k) % m;

    /* 3. 바퀴를 거꾸로 되짚으며 새 번호를 이전 번호로 되돌린다. */
    while (rounds > 0) {
        n = people[--rounds];
        r -= n % k;
        if (r < 0)
            r += n;             /* 바퀴 끝에 남은 n % k명 중 하나 */
        else
            r += r / (k - 1);   /* 앞에서 제외된 사람 수만큼 뒤로 민다 */
    }
    return r + 1;               /* 출력할 때 한 번만 1을 더한다 */
}

int main(void)
{
    long long n, k;

    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", survivor(n, k));
    return 0;
}
