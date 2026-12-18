#include <stdio.h>

/* 실제로 스택에 넣고 빼서 1..n이 나오는지 확인한다 */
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
    return next == n + 1;
}

/* 위치 i<j<k에서 p[k] < p[i] < p[j]인 세 수가 있는지 */
static int has_pattern(const int *p, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (p[k] < p[i] && p[i] < p[j])
                    return 1;
    return 0;
}

/* 이웃한 세 수만 볼 때 같은 모양이 있는지 */
static int has_adjacent(const int *p, int n)
{
    for (int i = 0; i + 2 < n; i++)
        if (p[i + 2] < p[i] && p[i] < p[i + 1])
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
    /* N = 1~8: 모든 순열을 실제로 정렬해 본다 */
    for (int n = 1; n <= 8; n++) {
        int p[8];
        long long cnt = 0, mismatch = 0, claim_wrong = 0;
        for (int i = 0; i < n; i++)
            p[i] = i + 1;
        do {
            int s = sortable(p, n);
            cnt += s;
            if (s == has_pattern(p, n))
                mismatch++;
            if (!s && !has_adjacent(p, n))
                claim_wrong++;
        } while (next_perm(p, n));
        printf("%d %lld\n", n, cnt);
        fprintf(stderr, "N=%d 두 판정이 어긋난 순열 %lld개, 이웃 주장의 반례 %lld개\n",
                n, mismatch, claim_wrong);
    }

    /* N = 15: 가장 큰 수의 위치로 나눈 점화식 */
    long long c[16] = {1};
    for (int n = 1; n <= 15; n++)
        for (int k = 0; k < n; k++)
            c[n] += c[k] * c[n - 1 - k];
    printf("15 %lld\n", c[15]);
    return 0;
}
