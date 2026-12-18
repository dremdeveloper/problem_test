#include <stdio.h>

static int perm[16];
static long long sortable;   /* 실제로 정렬된 순열 수 */
static long long mismatch;   /* 스택 판정과 모양 판정이 어긋난 순열 수 */

/* 실제로 스택에 넣어 본다. 정렬되면 1 */
static int simulate(int n)
{
    int st[16], top = 0, next = 1;

    for (int i = 0; i < n; i++) {
        st[top++] = perm[i];
        while (top > 0 && st[top - 1] == next) {
            top--;
            next++;
        }
    }
    return next == n + 1;
}

/* i < j < k에서 perm[k] < perm[i] < perm[j]인 곳이 있으면 1 */
static int has_pattern(int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (perm[k] < perm[i] && perm[i] < perm[j])
                    return 1;
    return 0;
}

static void generate(int pos, int n, unsigned used)
{
    if (pos == n) {
        int ok = simulate(n);
        sortable += ok;
        if (ok == has_pattern(n))
            mismatch++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (used & (1u << v))
            continue;
        perm[pos] = v;
        generate(pos + 1, n, used | (1u << v));
    }
}

int main(void)
{
    /* N = 1~8은 모든 순열을 실제로 확인한다 */
    for (int n = 1; n <= 8; n++) {
        sortable = 0;
        generate(0, n, 0);
        printf("%d %lld\n", n, sortable);
    }

    /* N = 15는 가장 큰 수의 위치로 나눈 점화식으로 센다 */
    long long c[16] = {1};
    for (int n = 1; n <= 15; n++)
        for (int k = 0; k < n; k++)
            c[n] += c[k] * c[n - 1 - k];
    printf("%d %lld\n", 15, c[15]);

    fprintf(stderr, "mismatch %lld\n", mismatch);
    return 0;
}
