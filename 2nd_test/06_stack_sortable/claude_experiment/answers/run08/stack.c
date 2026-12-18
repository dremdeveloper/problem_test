/* N = 1~8은 모든 순열을 실제로 스택에 넣어 세고, N = 15는 점화식으로 구한다.
   두 판정(스택, 세 수의 모양)이 어긋난 순열 수는 표준 오류로 출력한다.
   gcc -O2 -std=gnu11 stack.c -o stack */
#include <stdio.h>

static int sortable(const int *p, int n)
{
    int st[16], top = 0, next = 1;
    for (int i = 0; i < n; i++) {
        st[top++] = p[i];
        while (top > 0 && st[top - 1] == next) {
            top--;
            next++;
        }
    }
    return top == 0;
}

/* 위치 i < j < k에서 p[k] < p[i] < p[j]인 세 수가 있는가 */
static int has_pattern(const int *p, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (p[k] < p[i] && p[i] < p[j])
                    return 1;
    return 0;
}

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
    for (int a = i + 1, b = n - 1; a < b; a++, b--) {
        t = p[a]; p[a] = p[b]; p[b] = t;
    }
    return 1;
}

int main(void)
{
    long long c[16] = {1};
    for (int n = 1; n <= 15; n++)
        for (int k = 0; k < n; k++)
            c[n] += c[k] * c[n - 1 - k];

    for (int n = 1; n <= 8; n++) {
        int p[8];
        long long cnt = 0, mismatch = 0;
        for (int i = 0; i < n; i++)
            p[i] = i + 1;
        do {
            int s = sortable(p, n);
            cnt += s;
            if (s == has_pattern(p, n))
                mismatch++;
        } while (next_perm(p, n));
        printf("%d %lld\n", n, cnt);
        if (mismatch != 0 || cnt != c[n])
            fprintf(stderr, "N=%d mismatch=%lld recurrence=%lld\n",
                    n, mismatch, c[n]);
    }
    printf("15 %lld\n", c[15]);
    return 0;
}
