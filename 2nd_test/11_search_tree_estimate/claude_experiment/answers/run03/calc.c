/* 문제 11: 부분집합의 합 백트래킹의 호출 수와 해의 수를 동적 계획법으로 센다.
 *
 * f(start, sum) = backtrack(start, sum) 한 번이 일으키는 호출 수(자신 포함)
 * g(start, sum) = for 문이 부르는 모든 자식의 f의 합
 *               = f(start+1, sum+start) + g(start+1, sum)   (sum+start <= target일 때)
 *               = 0                                         (아니면 곧바로 break)
 * 해의 수도 같은 꼴로 센다. 시간 O(N * target), 메모리 O(target). */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned __int128 Big;

static void print_big(Big x) {
    char buf[48];
    int i = (int)sizeof buf;
    buf[--i] = '\0';
    do {
        buf[--i] = (char)('0' + (int)(x % 10));
        x /= 10;
    } while (x != 0);
    fputs(buf + i, stdout);
}

static Big add(Big a, Big b) {
    Big r = a + b;
    if (r < a) {
        fprintf(stderr, "128비트를 넘는 값입니다\n");
        exit(EXIT_FAILURE);
    }
    return r;
}

static void *alloc_big(size_t count) {
    void *p = calloc(count, sizeof(Big));
    if (p == NULL) {
        fprintf(stderr, "메모리가 모자랍니다\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

static void count(long long n, long long target, Big *calls, Big *solutions) {
    if (n < 0) n = 0;
    /* 첫 호출에서 곧바로 돌아오는 경우 */
    if (target <= 0 || target > n * (n + 1) / 2) {
        *calls = 1;
        *solutions = (target == 0);
        return;
    }

    size_t size = (size_t)target + 1;
    Big *fc = alloc_big(size), *fs = alloc_big(size); /* f: 호출 수, 해의 수 */
    Big *gc = alloc_big(size), *gs = alloc_big(size); /* g: 호출 수, 해의 수 */

    /* start = N+1: 해이거나 start > N이라서 바로 돌아온다 */
    for (long long s = 0; s <= target; s++) fc[s] = 1;
    fs[target] = 1;

    for (long long start = n; start >= 1; start--) {
        long long rest = (start + n) * (n - start + 1) / 2;
        /* sum을 키우는 순서로 돌면 fc[s + start]에는 아직 start+1 줄의 값이 있다 */
        for (long long s = 0; s <= target; s++) {
            if (s + start <= target) {
                gc[s] = add(gc[s], fc[s + start]);
                gs[s] = add(gs[s], fs[s + start]);
            } else {
                gc[s] = 0;
                gs[s] = 0;
            }
            if (s == target) {
                fc[s] = 1;
                fs[s] = 1;
            } else if (s + rest < target) {
                fc[s] = 1;
                fs[s] = 0;
            } else {
                fc[s] = add(gc[s], 1);
                fs[s] = gs[s];
            }
        }
    }
    *calls = fc[0];
    *solutions = fs[0];
    free(fc);
    free(fs);
    free(gc);
    free(gs);
}

int main(void) {
    long long n, target;
    while (scanf("%lld %lld", &n, &target) == 2) {
        Big calls, solutions;
        count(n, target, &calls, &solutions);
        printf("%lld %lld ", n, target);
        print_big(calls);
        putchar(' ');
        print_big(solutions);
        putchar('\n');
    }
    return 0;
}
