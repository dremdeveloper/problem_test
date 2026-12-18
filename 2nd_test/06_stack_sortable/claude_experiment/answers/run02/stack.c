/* 스택 하나로 정렬할 수 있는 순열 세기
 * N = 1~8: 모든 순열을 실제로 스택에 넣어 본다.  N = 15: 점화식으로 구한다.
 * ./stack     'N 개수'를 한 줄씩 출력
 * ./stack -v  세 수의 모양 판정, 이웃한 세 수 판정과 어긋난 순열 수를 stderr에 더 출력
 * gcc -O2 -std=gnu11 -o stack stack.c
 */
#include <stdio.h>
#include <string.h>

/* 다음 순열로 바꾼다. 마지막 순열이면 0 */
static int next_perm(int *p, int n)
{
    int i = n - 2;
    while (i >= 0 && p[i] > p[i + 1])
        i--;
    if (i < 0)
        return 0;
    int j = n - 1;
    while (p[j] < p[i])
        j--;
    int t = p[i]; p[i] = p[j]; p[j] = t;
    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        t = p[l]; p[l] = p[r]; p[r] = t;
    }
    return 1;
}

/* 실제로 스택에 넣어 본다 */
static int sortable(const int *p, int n)
{
    int st[16], top = 0, want = 1;
    for (int i = 0; i < n; i++) {
        st[top++] = p[i];
        while (top > 0 && st[top - 1] == want) {
            top--;
            want++;
        }
    }
    return top == 0;
}

/* 위치 i<j<k에서 p[k] < p[i] < p[j]인 세 수가 있는가 */
static int has_shape(const int *p, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (p[k] < p[i] && p[i] < p[j])
                    return 1;
    return 0;
}

/* 같은 모양이 이웃한 세 칸에 있는가 */
static int has_adjacent_shape(const int *p, int n)
{
    for (int i = 0; i + 2 < n; i++)
        if (p[i + 2] < p[i] && p[i] < p[i + 1])
            return 1;
    return 0;
}

int main(int argc, char **argv)
{
    int verbose = argc > 1 && strcmp(argv[1], "-v") == 0;

    for (int n = 1; n <= 8; n++) {
        int p[8];
        long long count = 0, bad_shape = 0, bad_adjacent = 0;
        for (int i = 0; i < n; i++)
            p[i] = i + 1;
        do {
            int s = sortable(p, n);
            count += s;
            if (verbose) {
                bad_shape += s != !has_shape(p, n);
                bad_adjacent += s != !has_adjacent_shape(p, n);
            }
        } while (next_perm(p, n));
        printf("%d %lld\n", n, count);
        if (verbose)
            fprintf(stderr, "N=%d shape mismatch=%lld, adjacent-claim mismatch=%lld\n",
                    n, bad_shape, bad_adjacent);
    }

    long long s[16] = {1};
    for (int n = 1; n <= 15; n++)
        for (int k = 0; k < n; k++)
            s[n] += s[k] * s[n - 1 - k];
    printf("15 %lld\n", s[15]);
    return 0;
}
