/* 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 구한다.
 *
 * calls[s] : backtrack(start, s)가 일으키는 호출 수(자신 포함)
 * sols[s]  : 그 아래에서 찾는 해의 수
 * fc[s], fs[s] : num = start..N인 for 문이 부르는 자식들의 합
 *
 * for 문의 합은 F(start, s) = f(start+1, s+start) + F(start+1, s)이므로
 * 한 줄에 O(N * 목푯값)이면 된다. start를 N+1에서 1로 내려가며 배열 하나를 덮어쓴다. */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 u128;

static int overflowed = 0;

static u128 add(u128 a, u128 b) {
    u128 c = a + b;
    if (c < a) overflowed = 1;
    return c;
}

static void print_u128(u128 v) {
    char buf[48];
    int i = 47;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    fputs(buf + i, stdout);
}

static void solve(long long N, long long T, u128 *outCalls, u128 *outSols) {
    if (T == 0) { *outCalls = 1; *outSols = 1; return; }
    /* 첫 호출에서 곧바로 돌아오는 경우 */
    if (T < 0 || N < 1 || N * (N + 1) / 2 < T) { *outCalls = 1; *outSols = 0; return; }

    size_t len = (size_t)T + 1;
    u128 *calls = malloc(len * sizeof *calls);
    u128 *sols = malloc(len * sizeof *sols);
    u128 *fc = calloc(len, sizeof *fc);
    u128 *fs = calloc(len, sizeof *fs);
    if (!calls || !sols || !fc || !fs) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }

    /* start = N + 1 */
    for (long long s = 0; s <= T; s++) {
        calls[s] = 1;
        sols[s] = (s == T);
    }
    for (long long start = N; start >= 1; start--) {
        long long rest = (start + N) * (N - start + 1) / 2;
        /* s를 키워 가면 calls[s + start]는 아직 start + 1의 값이다 */
        for (long long s = 0; s <= T; s++) {
            if (s + start <= T) {
                fc[s] = add(fc[s], calls[s + start]);
                fs[s] = add(fs[s], sols[s + start]);
            } else {
                fc[s] = 0;
                fs[s] = 0;
            }
            if (s == T) {
                calls[s] = 1;
                sols[s] = 1;
            } else if (s + rest < T) {
                calls[s] = 1;
                sols[s] = 0;
            } else {
                calls[s] = add(1, fc[s]);
                sols[s] = fs[s];
            }
        }
    }
    *outCalls = calls[0];
    *outSols = sols[0];
    free(calls);
    free(sols);
    free(fc);
    free(fs);
}

int main(void) {
    long long N, T;
    while (scanf("%lld %lld", &N, &T) == 2) {
        u128 c, s;
        overflowed = 0;
        solve(N, T, &c, &s);
        if (overflowed) fprintf(stderr, "경고: %lld %lld에서 128비트를 넘었습니다.\n", N, T);
        printf("%lld %lld ", N, T);
        print_u128(c);
        putchar(' ');
        print_u128(s);
        putchar('\n');
    }
    return 0;
}
