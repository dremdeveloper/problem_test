/* N = 1~8은 모든 순열을 실제로 스택에 넣어 세고, N = 15는 점화식으로 구한다.
 * 표준 출력에는 'N 개수'만 쓴다. 대조 결과가 어긋나면 표준 오류에 알린다.
 * ./stack 10 처럼 실행하면 N = 10까지 대조한다(출력 줄은 같다). */
#include <stdio.h>
#include <stdlib.h>

#define MAXN 15
typedef long long ll;

static ll cat[MAXN + 1];
static ll lim[MAXN + 1][MAXN + 1]; /* lim[K][n]: 스택 K칸으로 정렬되는 길이 n 순열의 수 */

static int next_permutation(int *p, int n) {
    int i = n - 2;
    while (i >= 0 && p[i] > p[i + 1]) i--;
    if (i < 0) return 0;
    int j = n - 1;
    while (p[j] < p[i]) j--;
    int t = p[i]; p[i] = p[j]; p[j] = t;
    for (int a = i + 1, b = n - 1; a < b; a++, b--) {
        t = p[a]; p[a] = p[b]; p[b] = t;
    }
    return 1;
}

/* 정렬되면 스택에 동시에 담긴 최대 개수, 안 되면 0 */
static int simulate(const int *p, int n) {
    int st[MAXN + 1], top = 0, next = 1, high = 0;
    for (int i = 0; i < n; i++) {
        st[top++] = p[i];
        if (top > high) high = top;
        while (top > 0 && st[top - 1] == next) {
            top--;
            next++;
        }
    }
    return top == 0 ? high : 0;
}

/* i < j < k에서 p[k] < p[i] < p[j]인 세 수가 있는가 */
static int has_pattern(const int *p, int n) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (p[j] > p[i])
                for (int k = j + 1; k < n; k++)
                    if (p[k] < p[i]) return 1;
    return 0;
}

static void fill_tables(void) {
    cat[0] = 1;
    for (int n = 1; n <= MAXN; n++)
        for (int k = 0; k < n; k++)
            cat[n] += cat[k] * cat[n - 1 - k];
    lim[0][0] = 1;
    for (int K = 1; K <= MAXN; K++) {
        lim[K][0] = 1;
        for (int n = 1; n <= MAXN; n++)
            for (int k = 0; k < n; k++)
                lim[K][n] += lim[K][k] * lim[K - 1][n - 1 - k];
    }
}

int main(int argc, char **argv) {
    int check = argc > 1 ? atoi(argv[1]) : 8;
    if (check < 8) check = 8;
    if (check > 11) check = 11;
    fill_tables();
    for (int n = 1; n <= check; n++) {
        int p[MAXN + 1];
        ll by_height[MAXN + 1] = {0}, sorted = 0, mismatch = 0;
        for (int i = 0; i < n; i++) p[i] = i + 1;
        do {
            int h = simulate(p, n);
            if (h) {
                sorted++;
                by_height[h]++;
            }
            if ((h != 0) == has_pattern(p, n)) mismatch++;
        } while (next_permutation(p, n));
        if (n <= 8) printf("%d %lld\n", n, sorted);
        if (mismatch) fprintf(stderr, "N=%d: 두 판정이 어긋난 순열 %lld개\n", n, mismatch);
        if (sorted != cat[n]) fprintf(stderr, "N=%d: 점화식과 다름\n", n);
        ll acc = 0;
        for (int K = 1; K <= n; K++) {
            acc += by_height[K];
            if (acc != lim[K][n]) fprintf(stderr, "N=%d K=%d: 점화식과 다름\n", n, K);
        }
    }
    printf("%d %lld\n", MAXN, cat[MAXN]);
    return 0;
}
