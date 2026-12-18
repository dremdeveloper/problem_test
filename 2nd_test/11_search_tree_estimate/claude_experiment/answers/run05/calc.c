/* 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 정확히 센다.
 *
 * f(start, sum) = backtrack(start, sum)이 일으키는 호출 수(자신 포함)
 * g(start, sum) = for문을 num = start부터 돌 때 자식들이 일으키는 호출 수의 합
 *               = g(start + 1, sum) + f(start + 1, sum + start)   (sum + start <= target일 때)
 * 바로 돌아오는 상태면 f = 1, 아니면 f = 1 + g. 해의 수도 같은 식으로 센다.
 * g를 sum만의 1차원 배열로 두고 start를 N에서 1로 줄인다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void print_u128(u128 x) {
    char buf[48];
    int i = (int)sizeof buf;
    buf[--i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(x % 10));
        x /= 10;
    } while (x > 0);
    fputs(&buf[i], stdout);
}

static int overflowed = 0;

static u128 add(u128 a, u128 b) {
    u128 s = a + b;
    if (s < a) overflowed = 1;
    return s;
}

/* g는 start 이후의 값이 담긴 상태라고 보고 f(start, sum)을 구한다. sum <= target */
static void visit(long long n, long long target, long long start, long long sum,
                  const u128 *gc, const u128 *gs, u128 *calls, u128 *sols) {
    *calls = 1;
    *sols = 0;
    if (sum == target) {
        *sols = 1;
        return;
    }
    if (start > n) return;
    if (sum + (start + n) * (n - start + 1) / 2 < target) return;
    *calls = add(1, gc[sum]);
    *sols = gs[sum];
}

static void solve(long long n, long long target, u128 *calls, u128 *sols) {
    *calls = 1;
    *sols = 0;
    if (target == 0) {
        *sols = 1;
        return;
    }
    if (target < 0 || n < 1 || n * (n + 1) / 2 < target) return;

    u128 *gc = calloc((size_t)target + 1, sizeof *gc);
    u128 *gs = calloc((size_t)target + 1, sizeof *gs);
    if (gc == NULL || gs == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    for (long long start = n; start >= 1; start--) {
        /* sum + start 칸은 아직 start + 1 때의 값이므로 작은 sum부터 고쳐도 된다 */
        for (long long sum = 0; sum + start <= target; sum++) {
            u128 c, s;
            visit(n, target, start + 1, sum + start, gc, gs, &c, &s);
            gc[sum] = add(gc[sum], c);
            gs[sum] = add(gs[sum], s);
        }
    }
    visit(n, target, 1, 0, gc, gs, calls, sols);
    free(gc);
    free(gs);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        u128 calls, sols;
        overflowed = 0;
        solve(n, target, &calls, &sols);
        if (overflowed) fprintf(stderr, "경고: N=%lld, 목푯값=%lld에서 128비트를 넘었습니다\n", n, target);
        printf("%lld %lld ", n, target);
        print_u128(calls);
        putchar(' ');
        print_u128(sols);
        putchar('\n');
    }
    return 0;
}
