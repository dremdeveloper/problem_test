## 핵심 아이디어

목표가 1, 2, …, N 순서로 내보내는 것이므로, 어떤 순열이든 할 수 있는 동작은 사실상 정해져 있습니다.

- 스택 맨 위가 "지금 내보내야 할 수"이면 바로 꺼냅니다. 미뤄 봐야 자리만 차지하고, 다른 수를 먼저 꺼내면 순서가 깨지기 때문입니다.
- 그렇지 않으면 다음 수를 받아 스택에 넣습니다.

그래서 정렬 가능한 순열 하나마다 push/pop 순서가 딱 하나로 정해지고, 반대로 올바른 push/pop 순서(push N번, pop N번, 어느 시점에도 pop 수가 push 수를 넘지 않음) 하나를 주면 그 순서로 정렬되는 입력 순열도 딱 하나로 정해집니다. 출력은 무조건 1, 2, …, N이니까, 몇 번째 pop이 어느 push로 들어온 수를 꺼내는지만 보면 입력의 어느 자리에 어떤 수가 있었는지가 거꾸로 결정됩니다.

즉 **정렬 가능한 순열의 수 = push를 +1, pop을 -1로 본 길이 2N 경로(Dyck 경로) 중에서 높이(스택에 쌓인 개수)가 끝까지 K를 넘지 않는 경로의 수**입니다. K ≥ N이면 제약이 없으므로 카탈란 수 C₁₅ = 9,694,845가 됩니다.

이건 "스택 높이 h" 하나만 상태로 두는 DP로 바로 셀 수 있습니다.

- `dp[h]` = 지금까지의 동작 후 스택에 h개가 있는 경우의 수
- push: h < K일 때 h → h+1
- pop: h > 0일 때 h → h−1
- 2N번 동작한 뒤 `dp[0]`이 답

아래 코드에는 이 DP와 함께, 작은 N에서 모든 순열을 직접 시뮬레이션해 DP 결과와 맞는지 확인하는 검증 코드도 넣었습니다.

## C 코드

```c
#include <stdio.h>
#include <string.h>

#define N 15
#define MAXN 20

/* 높이가 k 이하인 길이 2n Dyck 경로 수 = 용량 k 스택으로 정렬 가능한 순열 수 */
long long count_dp(int n, int k)
{
    long long dp[MAXN + 2], nx[MAXN + 2];

    memset(dp, 0, sizeof(dp));
    dp[0] = 1;                       /* 시작: 스택이 비어 있음 */

    for (int t = 0; t < 2 * n; t++) {
        memset(nx, 0, sizeof(nx));
        for (int h = 0; h <= k; h++) {
            if (dp[h] == 0) continue;
            if (h < k) nx[h + 1] += dp[h];   /* push */
            if (h > 0) nx[h - 1] += dp[h];   /* pop  */
        }
        memcpy(dp, nx, sizeof(dp));
    }
    return dp[0];                    /* 2n번 동작 후 스택이 비어 있어야 함 */
}

/* ---------- 검증용: 작은 n에서 모든 순열을 직접 시뮬레이션 ---------- */

/* 용량 k 스택으로 perm을 1..n 순서로 내보낼 수 있으면 1 */
int sortable(const int *perm, int n, int k)
{
    int stack[MAXN], top = 0, need = 1;

    for (int i = 0; i < n; i++) {
        if (top == k) return 0;      /* 넣을 자리가 없음 */
        stack[top++] = perm[i];
        while (top > 0 && stack[top - 1] == need) {   /* 꺼낼 수 있으면 바로 꺼냄 */
            top--;
            need++;
        }
    }
    return top == 0;
}

/* 사전순 다음 순열. 마지막 순열이면 0 반환 */
int next_permutation(int *a, int n)
{
    int i = n - 2;
    while (i >= 0 && a[i] > a[i + 1]) i--;
    if (i < 0) return 0;

    int j = n - 1;
    while (a[j] < a[i]) j--;
    int tmp = a[i]; a[i] = a[j]; a[j] = tmp;

    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        tmp = a[l]; a[l] = a[r]; a[r] = tmp;
    }
    return 1;
}

long long count_brute(int n, int k)
{
    int perm[MAXN];
    long long cnt = 0;

    for (int i = 0; i < n; i++) perm[i] = i + 1;
    do {
        cnt += sortable(perm, n, k);
    } while (next_permutation(perm, n));
    return cnt;
}

int main(void)
{
    /* 1) n = 1..8에서 DP와 완전 탐색 결과 비교 */
    for (int n = 1; n <= 8; n++) {
        for (int k = 1; k <= n; k++) {
            if (count_dp(n, k) != count_brute(n, k)) {
                printf("불일치: n=%d k=%d dp=%lld brute=%lld\n",
                       n, k, count_dp(n, k), count_brute(n, k));
                return 1;
            }
        }
    }
    printf("검증 통과 (n = 1..8)\n\n");

    /* 2) N = 15, K = 1..15 결과 */
    for (int k = 1; k <= N; k++)
        printf("K = %2d : %lld\n", k, count_dp(N, k));

    return 0;
}
```

## N = 15일 때 결과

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

이 값들이 맞는지는 몇 가지 알려진 공식으로 따로 확인할 수 있습니다.

- K = 1: 이미 정렬된 순열 하나뿐이라 1입니다.
- K = 2: 2^(N−1) = 2^14 = 16,384
- K = 3: 피보나치 수 F(2N−1) = F(29) = 514,229
- K = 4: (3^(N−1) + 1) / 2 = (4,782,969 + 1) / 2 = 2,391,485
- K = 14: 카탈란 수에서 "15개를 전부 쌓아야 하는" 경우 하나(입력이 15, 14, …, 1인 경우)만 빠지므로 9,694,845 − 1
- K = 15: 제약이 없으니 카탈란 수 C₁₅ = 9,694,845

일반식이 필요하면 반사 원리로 닫힌 형태도 만들 수 있습니다.

> 개수(N, K) = Σⱼ [ C(2N, N + j(K+2)) − C(2N, N + j(K+2) − 1) ]  (j는 모든 정수)

위 표는 이 식으로 계산해도 같은 값이 나옵니다.

## 참고: 스택을 거치지 않고 바로 내보낼 수 있다면

문제에서 "들어온 수는 스택에 넣거나"라고 했으므로, 위 답은 **모든 수가 반드시 스택을 한 번 거친다**고 보고 계산한 것입니다. 만약 들어온 수가 마침 지금 필요한 수일 때 스택에 넣지 않고 바로 출력할 수 있는 규칙이라면, 그 수는 자리를 차지하지 않으니 용량이 한 칸 더 있는 것과 같아집니다. 이 경우 답은 위 표에서 K+1 칸의 값이 됩니다(예: K = 1이면 16,384, K ≥ 14이면 9,694,845). 코드에서는 `count_dp(N, k + 1)`로 바꾸기만 하면 됩니다.
