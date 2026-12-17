## 핵심 아이디어: 연산 순서가 하나로 정해집니다

스택 하나로 오름차순 출력을 만들 때, 각 순간에 할 수 있는 행동은 사실상 하나로 정해집니다.

- 스택 맨 위의 수가 "지금 출력해야 할 수"(need)이면 **반드시 꺼내야** 합니다. 그 위에 다른 수를 쌓으면 need가 묻혀서 영영 먼저 꺼낼 수 없기 때문입니다.
- 그렇지 않으면 **다음 수를 넣는 수밖에** 없습니다.

그래서 정렬 가능한 순열 하나마다 push/pop 순서가 딱 하나 대응하고, 반대로 "push N번, pop N번이고 어느 시점에서도 pop이 push보다 많지 않은" 순서 하나마다 그 순서로 정렬되는 순열이 딱 하나 있습니다. push를 위(↗), pop을 아래(↘)로 그리면 이것은 길이 2N짜리 **Dyck 경로**이고, 경로의 높이가 곧 그 시점의 스택 크기입니다.

따라서

> 용량 K 스택으로 정렬 가능한 길이 N 순열의 수 = 높이가 K 이하인 반길이 N Dyck 경로의 수

가 됩니다. K가 충분히 크면(K ≥ N) 카탈랑 수 C(N)이 나옵니다.

## C 코드

`count_sortable()`이 높이 제한 DP로 답을 구하고, `brute_force()`는 작은 N에서 실제로 모든 순열을 스택에 넣어 보며 DP 결과가 맞는지 확인하는 검증용입니다.

```c
#include <stdio.h>

#define MAXN 15

/* 용량 k인 스택으로 정렬할 수 있는 길이 n 순열의 수
 * = 높이가 k 이하인 Dyck 경로(push=+1, pop=-1, 길이 2n)의 수 */
long long count_sortable(int n, int k)
{
    long long dp[MAXN + 2] = {0}, next[MAXN + 2];

    dp[0] = 1;                       /* 처음엔 스택이 비어 있음 */
    for (int step = 0; step < 2 * n; step++) {
        for (int h = 0; h <= k; h++) next[h] = 0;
        for (int h = 0; h <= k; h++) {
            if (dp[h] == 0) continue;
            if (h + 1 <= k) next[h + 1] += dp[h];   /* push */
            if (h - 1 >= 0) next[h - 1] += dp[h];   /* pop  */
        }
        for (int h = 0; h <= k; h++) dp[h] = next[h];
    }
    return dp[0];                    /* 2n번 연산 뒤 스택이 비어 있어야 함 */
}

/* ---------- 검증용: 작은 n에서 모든 순열을 직접 시뮬레이션 ---------- */

/* 순열 p를 정렬하는 데 필요한 최대 스택 크기, 정렬 불가면 -1 */
int max_stack_needed(const int *p, int n)
{
    int st[MAXN], top = 0, need = 1, maxh = 0;

    for (int i = 0; i < n; i++) {
        st[top++] = p[i];
        if (top > maxh) maxh = top;
        while (top > 0 && st[top - 1] == need) {   /* 꺼낼 수 있으면 꺼낸다 */
            top--;
            need++;
        }
    }
    return top == 0 ? maxh : -1;
}

static int perm[MAXN], used[MAXN + 1];
static long long need_cnt[MAXN + 2];   /* need_cnt[h]: 최대 스택 크기가 h인 순열 수 */

void gen(int pos, int n)
{
    if (pos == n) {
        int h = max_stack_needed(perm, n);
        if (h >= 0) need_cnt[h]++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (used[v]) continue;
        used[v] = 1;
        perm[pos] = v;
        gen(pos + 1, n);
        used[v] = 0;
    }
}

/* 브루트포스 결과와 DP 결과 비교 (n은 10 이하 권장) */
int brute_force_check(int n)
{
    for (int h = 0; h <= n + 1; h++) need_cnt[h] = 0;
    gen(0, n);

    long long acc = 0;
    for (int k = 1; k <= n; k++) {
        acc += need_cnt[k];          /* 최대 스택 크기 <= k 인 순열 수 */
        if (acc != count_sortable(n, k)) {
            printf("불일치: n=%d, k=%d (brute=%lld, dp=%lld)\n",
                   n, k, acc, count_sortable(n, k));
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    /* 작은 n에서 DP가 실제 시뮬레이션과 같은지 먼저 확인 */
    for (int n = 1; n <= 8; n++) {
        if (!brute_force_check(n)) return 1;
    }
    printf("n = 1..8 브루트포스 검증 통과\n\n");

    int n = 15;
    for (int k = 1; k <= n; k++) {
        printf("K = %2d : %lld\n", k, count_sortable(n, k));
    }
    return 0;
}
```

시간 복잡도는 K 하나당 O(N·K)라서 N = 15에서는 순식간에 끝납니다. 15! ≈ 1.3조 개 순열을 직접 돌리는 방식은 현실적이지 않으니, 브루트포스는 n ≤ 8 정도에서 검증용으로만 씁니다.

## N = 15 결과

| K | 정렬 가능한 순열 수 |
|---:|---:|
| 1 | 1 |
| 2 | 16,384 |
| 3 | 514,229 |
| 4 | 2,391,485 |
| 5 | 5,057,369 |
| 6 | 7,319,744 |
| 7 | 8,704,089 |
| 8 | 9,358,677 |
| 9 | 9,603,089 |
| 10 | 9,675,125 |
| 11 | 9,691,625 |
| 12 | 9,694,469 |
| 13 | 9,694,817 |
| 14 | 9,694,844 |
| 15 | 9,694,845 |

몇 개는 닫힌 식으로도 바로 확인할 수 있습니다.

- **K = 1**: 넣자마자 꺼내야 하므로 이미 1, 2, …, 15 순서인 순열 하나뿐입니다.
- **K = 2**: 2^(N−1) = 2^14 = 16,384
- **K = 3**: 홀수 번째 피보나치 수 F(2N−1) = F(29) = 514,229
- **K = 4**: (3^(N−1) + 1) / 2 = (3^14 + 1) / 2 = 2,391,485
- **K = 15**: 제한이 없는 것과 같으므로 카탈랑 수 C(15) = 9,694,845
- **K = 14**: 높이 15인 경로(1, 2, …, 15를 다 넣은 뒤 다 꺼내는 경우, 즉 15, 14, …, 1 순열) 하나만 빠지므로 C(15) − 1
- **K = 13**: 높이가 정확히 14인 경로가 2·14 − 1 = 27개 더 빠져서 C(15) − 28

일반적으로는 반사 원리로 다음 식이 성립하고, 위 표의 값은 이 식으로도 똑같이 나옵니다.

```
a(N, K) = Σ_{j=-∞..∞} [ C(2N, N + j(K+2)) − C(2N, N + j(K+2) + 1) ]
```

(C(a, b)는 이항계수, b가 0..a 범위를 벗어나면 0)

K가 커질수록 값이 빠르게 카탈랑 수에 수렴하는 걸 볼 수 있는데, 대략 K = 9 정도만 돼도 정렬 가능한 순열의 99% 이상을 처리할 수 있습니다.
