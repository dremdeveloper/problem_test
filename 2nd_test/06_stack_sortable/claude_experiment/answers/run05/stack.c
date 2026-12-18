/* 스택 하나로 정렬할 수 있는 순열 세기
 * 표준 출력: N = 1~8과 15에 대해 'N 개수'
 * 표준 오류: 세 수 모양 판정과의 불일치 수, 이웃한 세 수 주장의 반례 수,
 *            스택 크기 제한 K별 개수와 점화식의 불일치 수 */
#include <stdio.h>

#define MAXN 15

static long long cat[MAXN + 1];            /* 크기 제한이 없을 때 */
static long long lim[MAXN + 1][MAXN + 1];  /* lim[K][N]: 크기가 K로 제한될 때 */

static int next_perm(int *a, int n) {
    int i = n - 2;
    while (i >= 0 && a[i] > a[i + 1]) i--;
    if (i < 0) return 0;
    int j = n - 1;
    while (a[j] < a[i]) j--;
    int t = a[i]; a[i] = a[j]; a[j] = t;
    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        t = a[l]; a[l] = a[r]; a[r] = t;
    }
    return 1;
}

/* 정렬할 수 있으면 필요한 스택 크기, 없으면 0 */
static int simulate(const int *a, int n) {
    int st[MAXN], top = 0, next = 1, peak = 0;
    for (int i = 0; i < n; i++) {
        st[top++] = a[i];
        if (top > peak) peak = top;
        while (top > 0 && st[top - 1] == next) { top--; next++; }
    }
    return top == 0 ? peak : 0;
}

/* 위치 i < j < k에서 a[k] < a[i] < a[j]인 세 수가 있는가 */
static int has_pattern(const int *a, int n) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (a[i] < a[j])
                for (int k = j + 1; k < n; k++)
                    if (a[k] < a[i]) return 1;
    return 0;
}

static int has_adjacent_pattern(const int *a, int n) {
    for (int i = 0; i + 2 < n; i++)
        if (a[i + 2] < a[i] && a[i] < a[i + 1]) return 1;
    return 0;
}

int main(void) {
    cat[0] = 1;
    for (int n = 1; n <= MAXN; n++)
        for (int k = 0; k < n; k++)
            cat[n] += cat[k] * cat[n - 1 - k];

    lim[0][0] = 1;
    for (int K = 1; K <= MAXN; K++) {
        lim[K][0] = 1;
        for (int n = 1; n <= MAXN; n++)
            for (int k = 0; k < n; k++)
                lim[K][n] += lim[K - 1][k] * lim[K][n - 1 - k];
    }

    for (int n = 1; n <= 8; n++) {
        int a[MAXN];
        long long count = 0, mismatch = 0, claim_fail = 0, lim_fail = 0;
        long long by_peak[MAXN + 1] = {0};
        for (int i = 0; i < n; i++) a[i] = i + 1;
        do {
            int need = simulate(a, n);
            int ok = need > 0;
            count += ok;
            if (ok) by_peak[need]++;
            if (ok == has_pattern(a, n)) mismatch++;
            if (!ok && !has_adjacent_pattern(a, n)) claim_fail++;
        } while (next_perm(a, n));
        long long acc = 0;
        for (int K = 1; K <= n; K++) {
            acc += by_peak[K];
            if (acc != lim[K][n]) lim_fail++;
        }
        printf("%d %lld\n", n, count);
        fprintf(stderr, "N=%d 모양 판정 불일치 %lld, 이웃 세 수 주장의 반례 %lld, K별 불일치 %lld\n",
                n, mismatch, claim_fail, lim_fail);
    }
    printf("%d %lld\n", MAXN, cat[MAXN]);
    return 0;
}
