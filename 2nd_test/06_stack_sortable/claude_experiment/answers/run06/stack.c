/* 스택 하나로 정렬할 수 있는 순열 세기
 * 컴파일: gcc -O2 -std=gnu11 stack.c -o stack
 * 사용:   ./stack         N = 1~8, 15의 'N 개수'를 표준 출력으로 낸다.
 *                         두 판정의 대조 결과는 표준 오류로 낸다.
 *         ./stack check   스택 크기 K 제한을 N <= 10에서 전수 대조하고 N = 15의 값을 낸다.
 */
#include <stdio.h>
#include <string.h>

typedef long long ll;

/* 정렬되면 스택에 동시에 담긴 최대 개수, 안 되면 0 */
static int sort_height(const int *p, int n)
{
    int st[16], top = 0, next = 1, high = 0;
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

/* i < j < k이고 p[k] < p[i] < p[j]인 곳이 있는가 */
static int has_231(const int *p, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (p[i] < p[j])
                for (int k = j + 1; k < n; k++)
                    if (p[k] < p[i]) return 1;
    return 0;
}

/* 이웃한 세 수만 볼 때 같은 모양이 있는가 */
static int has_adjacent_231(const int *p, int n)
{
    for (int i = 0; i + 2 < n; i++)
        if (p[i + 2] < p[i] && p[i] < p[i + 1]) return 1;
    return 0;
}

static int next_perm(int *p, int n)
{
    int i = n - 2, j = n - 1;
    while (i >= 0 && p[i] > p[i + 1]) i--;
    if (i < 0) return 0;
    while (p[j] < p[i]) j--;
    int t = p[i]; p[i] = p[j]; p[j] = t;
    for (int a = i + 1, b = n - 1; a < b; a++, b--) {
        t = p[a]; p[a] = p[b]; p[b] = t;
    }
    return 1;
}

/* 높이가 0 이상 k 이하인 길이 2n 산 모양 경로의 수 */
static ll paths(int n, int k)
{
    ll a[20] = {1};
    for (int s = 0; s < 2 * n; s++) {
        ll b[20] = {0};
        for (int h = 0; h <= k; h++) {
            if (h > 0) b[h - 1] += a[h];
            if (h < k) b[h + 1] += a[h];
        }
        memcpy(a, b, sizeof a);
    }
    return a[0];
}

static int check(void)
{
    int bad = 0;
    for (int n = 1; n <= 10; n++) {
        int p[16];
        ll by_height[16] = {0}, sum = 0;
        for (int i = 0; i < n; i++) p[i] = i + 1;
        do by_height[sort_height(p, n)]++; while (next_perm(p, n));
        printf("%d", n);
        for (int k = 1; k <= n; k++) {
            sum += by_height[k];
            printf(" %lld", sum);
            if (sum != paths(n, k)) bad++;
        }
        printf("\n");
    }
    printf("15");
    for (int k = 1; k <= 15; k++) printf(" %lld", paths(15, k));
    printf("\n어긋난 칸 %d개\n", bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "check") == 0) return check();

    for (int n = 1; n <= 8; n++) {
        int p[16];
        ll cnt = 0, differ = 0, claim_wrong = 0;
        for (int i = 0; i < n; i++) p[i] = i + 1;
        do {
            int ok = sort_height(p, n) > 0;
            cnt += ok;
            if (ok == has_231(p, n)) differ++;
            if (!ok && !has_adjacent_231(p, n)) claim_wrong++;
        } while (next_perm(p, n));
        printf("%d %lld\n", n, cnt);
        fprintf(stderr, "N=%d 두 판정이 어긋난 순열 %lld개, 이웃한 세 수 주장의 반례 %lld개\n",
                n, differ, claim_wrong);
    }

    ll c[16] = {1};
    for (int n = 1; n <= 15; n++)
        for (int k = 0; k < n; k++) c[n] += c[k] * c[n - 1 - k];
    printf("15 %lld\n", c[15]);
    return 0;
}
