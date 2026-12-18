/* 스택 하나로 정렬할 수 있는 순열의 개수
 * 표준 출력: N = 1~8, 15에 대해 'N 개수'
 *   N = 1~8은 모든 순열을 실제로 스택에 넣어 보고 센다.
 *   N = 15는 점화식 f(N) = sum f(k) f(N-1-k)로 구한다.
 * 표준 오류: 시뮬레이션, 세 수 모양, 이웃한 세 수 주장이 어긋난 순열 수
 * 컴파일: gcc -O2 -std=gnu11 -o stack stack.c
 */
#include <stdio.h>
#include <stdbool.h>

#define MAXB 8

static int n;
static int perm[MAXB];
static bool used[MAXB + 1];
static long long sortable_cnt, pattern_diff, claim_diff;

/* 꺼낼 수 있으면 바로 꺼내면서 실제로 정렬해 본다 */
static bool simulate(void)
{
    int st[MAXB], top = 0, next = 1;
    for (int i = 0; i < n; i++) {
        st[top++] = perm[i];
        while (top > 0 && st[top - 1] == next) {
            top--;
            next++;
        }
    }
    return top == 0;
}

/* 위치 i < j < k에 값 c < a < b인 a, b, c가 있는가 */
static bool has_pattern(void)
{
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (perm[k] < perm[i] && perm[i] < perm[j])
                    return true;
    return false;
}

/* 이웃한 세 수에 같은 모양이 있는가 */
static bool has_adjacent_pattern(void)
{
    for (int i = 0; i + 2 < n; i++)
        if (perm[i + 2] < perm[i] && perm[i] < perm[i + 1])
            return true;
    return false;
}

static void permute(int pos)
{
    if (pos == n) {
        bool ok = simulate();
        sortable_cnt += ok;
        pattern_diff += (ok == has_pattern());
        claim_diff += (ok == has_adjacent_pattern());
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (used[v])
            continue;
        used[v] = true;
        perm[pos] = v;
        permute(pos + 1);
        used[v] = false;
    }
}

int main(void)
{
    long long f[16] = {1};
    for (int i = 1; i <= 15; i++)
        for (int k = 0; k < i; k++)
            f[i] += f[k] * f[i - 1 - k];

    for (n = 1; n <= MAXB; n++) {
        sortable_cnt = pattern_diff = claim_diff = 0;
        permute(0);
        printf("%d %lld\n", n, sortable_cnt);
        fprintf(stderr, "N=%d 점화식=%lld 세 수 판정과 어긋남=%lld 이웃한 세 수 주장과 어긋남=%lld\n",
                n, f[n], pattern_diff, claim_diff);
    }
    printf("15 %lld\n", f[15]);
    return 0;
}
