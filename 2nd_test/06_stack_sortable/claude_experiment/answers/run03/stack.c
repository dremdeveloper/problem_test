/* 스택 하나로 정렬할 수 있는 순열 세기
 * 컴파일: gcc -O2 -std=gnu11 stack.c -o stack
 * ./stack     N = 1~8은 모든 순열을 실제로 정렬해 보고, N = 15는 점화식으로 'N 개수' 출력
 *             (세 수 모양 판정과 어긋난 순열 수, 이웃한 세 수 주장의 결과는 표준 오류로 출력)
 * ./stack k   스택 크기 제한 K별 개수를 'N K=1 K=2 … K=N' 꼴로 N = 1~15 출력
 *             (N <= 10은 모든 순열을 실제로 정렬한 결과와 대조해 표준 오류로 보고)
 */
#include <stdio.h>
#include <string.h>

#define MAXN 16

/* 그리디로 정렬해 본다. 정렬되면 필요했던 최대 스택 크기(>=1), 안 되면 0 */
static int simulate(const int *p, int n)
{
    int st[MAXN], top = 0, next = 1, mx = 0;
    for (int i = 0; i < n; i++) {
        st[top++] = p[i];
        if (top > mx)
            mx = top;
        while (top > 0 && st[top - 1] == next) {
            top--;
            next++;
        }
    }
    return top == 0 ? mx : 0;
}

/* 위치 i<j<k, 값 c<a<b (a=p[i], b=p[j], c=p[k]) 모양이 있는가 */
static int has_231(const int *p, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (p[i] < p[j])
                for (int k = j + 1; k < n; k++)
                    if (p[k] < p[i])
                        return 1;
    return 0;
}

/* 이웃한 세 수에서 가운데가 가장 크고 마지막이 가장 작은 곳이 있는가 */
static int has_adjacent_231(const int *p, int n)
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

/* D[K][n]: 스택에 최대 K개까지 담을 수 있을 때 정렬되는 길이 n 순열 수 */
static long long D[MAXN + 1][MAXN + 1];

static void build_table(void)
{
    memset(D, 0, sizeof D);
    D[0][0] = 1;
    for (int K = 1; K <= MAXN; K++) {
        D[K][0] = 1;
        for (int n = 1; n <= MAXN; n++)
            for (int k = 0; k < n; k++)       /* 가장 큰 수 앞에 k개 */
                D[K][n] += D[K][k] * D[K - 1][n - 1 - k];
    }
}

int main(int argc, char **argv)
{
    build_table();
    int p[MAXN];

    if (argc > 1 && strcmp(argv[1], "k") == 0) {
        for (int n = 1; n <= 15; n++) {
            if (n <= 10) {
                long long cnt[MAXN + 1] = {0};
                for (int i = 0; i < n; i++)
                    p[i] = i + 1;
                do {
                    int d = simulate(p, n);
                    if (d)
                        for (int K = d; K <= n; K++)
                            cnt[K]++;
                } while (next_perm(p, n));
                int bad = 0;
                for (int K = 1; K <= n; K++)
                    if (cnt[K] != D[K][n])
                        bad++;
                fprintf(stderr, "N=%d: 실제 정렬과 점화식이 다른 K %d개\n", n, bad);
            }
            printf("%d", n);
            for (int K = 1; K <= n; K++)
                printf(" %lld", D[K][n]);
            printf("\n");
        }
        return 0;
    }

    for (int n = 1; n <= 8; n++) {
        long long sortable = 0, mismatch = 0, claim_wrong = 0;
        for (int i = 0; i < n; i++)
            p[i] = i + 1;
        do {
            int ok = simulate(p, n) != 0;
            sortable += ok;
            if (ok == has_231(p, n))
                mismatch++;
            if (!has_adjacent_231(p, n) && !ok)
                claim_wrong++;
        } while (next_perm(p, n));
        printf("%d %lld\n", n, sortable);
        fprintf(stderr, "N=%d: 세 수 모양 판정과 어긋난 순열 %lld개, "
                "이웃 세 수 주장의 반례 %lld개\n", n, mismatch, claim_wrong);
    }
    printf("15 %lld\n", D[15][15]);
    return 0;
}
