/* subset_knuth.c, subset_knuth_spread.c가 함께 쓰는 부분입니다.
 * 커누스(Knuth)의 추정: 뿌리에서 출발해 자식 중 하나를 무작위로 골라 내려가며,
 * 지나온 깊이마다 "그 깊이까지 자식 수를 곱한 값"을 더합니다.
 * 1 + d1 + d1*d2 + d1*d2*d3 + ...  (d는 지나온 칸마다의 자식 수)
 * 이 값의 평균은 정확히 전체 호출 수와 같지만, 한 번 한 번의 값은 크게 흔들립니다. */
#include <stdint.h>

static uint64_t rng_state = 88172645463325252ULL;
/* 씨앗을 바꾸면 다른 경로들을 고릅니다. 씨앗을 주지 않으면 늘 같은 경로를 고릅니다. */
static void set_seed(uint64_t seed)
{
    rng_state = seed * 0x9E3779B97F4A7C15ULL + 0x5DEECE66DULL;
    if (rng_state == 0) rng_state = 1;
}

static uint64_t next_random(void)
{
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return rng_state;
}

static int maxRemainingSum(int start, int N)
{
    if (start > N) return 0;
    return (start + N) * (N - start + 1) / 2;
}

/* 12장 backtrack( )과 똑같은 규칙으로, 경로 하나를 따라 내려가며 추정값 하나를 만듭니다. */
static long double one_path(int N, int target)
{
    long double est = 1.0L, weight = 1.0L;
    int start = 1, sum = 0;
    for (;;) {
        if (sum == target || sum > target || start > N) break;
        if (sum + maxRemainingSum(start, N) < target) break;
        int d = 0;
        for (int num = start; num <= N && sum + num <= target; num++) d++;
        if (d == 0) break;
        weight *= d;
        est += weight;
        int num = start + (int)(next_random() % (uint64_t)d);
        sum += num;
        start = num + 1;
    }
    return est;
}
