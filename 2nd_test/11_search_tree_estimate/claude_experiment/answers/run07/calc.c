/* 문제 11: 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 구한다.
 *
 * calls(start, sum) = 1 + (num = start..N, sum + num <= target인 num마다
 *                          calls(num + 1, sum + num)의 합)
 * 합 부분을 G(start, sum)이라 하면
 *   G(start, sum) = calls(start + 1, sum + start) + G(start + 1, sum)
 * 이므로 상태마다 덧셈 한 번이면 된다. start는 N에서 1로 내려가며 배열을 재사용한다.
 * 호출 수는 2^N 이하이므로 128비트 정수로 N = 127까지 안전하다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static void print_u128(u128 v) {
    char buf[48];
    int i = 47;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v > 0);
    fputs(buf + i, stdout);
}

static void solve(long long n, long long target, u128 *calls, u128 *sols) {
    long long total = n > 0 ? n * (n + 1) / 2 : 0;

    *calls = 1;
    *sols = (target == 0);
    if (target <= 0 || total < target) return;   /* 첫 호출에서 곧바로 돌아온다 */

    size_t size = (size_t)target + 1;
    u128 *F = malloc(size * sizeof *F);          /* calls(start, sum) */
    u128 *S = malloc(size * sizeof *S);          /* 해의 수 */
    u128 *G = calloc(size, sizeof *G);           /* 자식들의 calls 합 */
    u128 *H = calloc(size, sizeof *H);           /* 자식들의 해의 수 합 */
    if (!F || !S || !G || !H) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }

    /* start = N + 1 */
    for (long long s = 0; s <= target; s++) {
        F[s] = 1;
        S[s] = (s == target);
    }

    long long tail = 0;                          /* start + ... + N */
    for (long long start = n; start >= 1; start--) {
        tail += start;
        /* s가 커지는 순서로 보면 F[s + start]는 아직 start + 1의 값이다 */
        for (long long s = 0; s <= target; s++) {
            if (s + start <= target) {
                G[s] += F[s + start];
                H[s] += S[s + start];
            }
            if (s == target) {
                F[s] = 1;
                S[s] = 1;
            } else if (s + tail < target) {
                F[s] = 1;
                S[s] = 0;
            } else {
                F[s] = 1 + G[s];
                S[s] = H[s];
            }
        }
    }
    *calls = F[0];
    *sols = S[0];
    free(F);
    free(S);
    free(G);
    free(H);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        u128 calls, sols;
        solve(n, target, &calls, &sols);
        printf("%lld %lld ", n, target);
        print_u128(calls);
        putchar(' ');
        print_u128(sols);
        putchar('\n');
    }
    return 0;
}
