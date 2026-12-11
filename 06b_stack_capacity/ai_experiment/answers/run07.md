## 핵심 아이디어: 순열 개수 = 높이 K 이하인 딕 경로 개수

출력 순서가 1, 2, …, N으로 정해져 있으면, 어떤 순열을 정렬하는 방법은 사실상 하나뿐입니다.

- 스택 맨 위가 지금 내보내야 할 수와 같으면 **반드시 바로 꺼내야** 합니다. 그 위에 다른 수를 올리면 그 수는 영영 못 꺼내기 때문입니다.
- 그렇지 않으면 다음 수를 넣는 수밖에 없습니다.

그래서 정렬 가능한 순열 하나마다 push/pop 순서가 딱 하나 정해지고, 반대로 push N번, pop N번으로 이루어진 올바른 순서(스택이 음수가 되지 않는 순서, 즉 딕 경로) 하나를 주면 "pop되는 순서가 1, 2, …, N"이 되도록 수를 붙여서 입력 순열을 거꾸로 복원할 수 있습니다. 이 대응은 일대일입니다. 용량 제한이 없으면 그 개수가 카탈란 수 C(15) = 9,694,845가 되는 것도 이 때문입니다.

용량이 K라는 조건은 "스택에 쌓인 개수가 어느 순간에도 K를 넘지 않는다", 즉 **딕 경로의 최대 높이가 K 이하**라는 조건과 같습니다. 따라서 답은 길이 2N(=30)이고 높이가 0~K 사이에 머무는 딕 경로의 수입니다.

이건 간단한 DP로 셀 수 있습니다. `dp[h]` = 지금까지의 연산 후 스택에 h개가 들어 있는 경우의 수로 두고, 2N번 동안 push(h → h+1, 단 h+1 ≤ K)와 pop(h → h−1, 단 h ≥ 1)으로 전이한 뒤 마지막에 `dp[0]`을 읽으면 됩니다. 시간은 O(N·K)라 N = 15에서는 순식간입니다.

## C 코드

DP로 N = 15의 답을 구하고, 혹시 위의 대응 관계를 의심할 수 있으니 N ≤ 8에서는 모든 순열을 실제로 스택에 통과시켜 보는 완전 탐색 결과와 DP 결과가 같은지도 함께 확인하도록 했습니다.

```c
#include <stdio.h>
#include <string.h>

#define MAXN 15

/* 길이 2n, 높이가 0..k 사이에 머무는 딕 경로의 수
   = 용량 k인 스택 하나로 정렬 가능한 길이 n 순열의 수 */
long long count_dp(int n, int k)
{
    long long dp[MAXN + 2], next[MAXN + 2];

    memset(dp, 0, sizeof(dp));
    dp[0] = 1;                                   /* 처음엔 스택이 비어 있음 */

    for (int step = 0; step < 2 * n; step++) {
        memset(next, 0, sizeof(next));
        for (int h = 0; h <= k; h++) {
            if (dp[h] == 0) continue;
            if (h + 1 <= k) next[h + 1] += dp[h];   /* push */
            if (h >= 1)     next[h - 1] += dp[h];   /* pop  */
        }
        memcpy(dp, next, sizeof(dp));
    }
    return dp[0];                                /* 2n번 뒤 다시 빈 스택 */
}

/* 순열 p를 용량 k 스택으로 정렬할 수 있는지 실제로 시뮬레이션 */
int sortable(const int *p, int n, int k)
{
    int stack[MAXN + 1], top = 0, need = 1;

    for (int i = 0; i < n; i++) {
        if (top == k) return 0;                  /* 넣을 자리가 없음 */
        stack[top++] = p[i];
        while (top > 0 && stack[top - 1] == need) {   /* 꺼낼 수 있으면 바로 꺼냄 */
            top--;
            need++;
        }
    }
    return top == 0;
}

/* 사전순 다음 순열 (없으면 0 반환) */
int next_permutation(int *a, int n)
{
    int i = n - 2;
    while (i >= 0 && a[i] >= a[i + 1]) i--;
    if (i < 0) return 0;

    int j = n - 1;
    while (a[j] <= a[i]) j--;
    int t = a[i]; a[i] = a[j]; a[j] = t;

    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        t = a[l]; a[l] = a[r]; a[r] = t;
    }
    return 1;
}

long long count_brute(int n, int k)
{
    int p[MAXN];
    long long cnt = 0;

    for (int i = 0; i < n; i++) p[i] = i + 1;
    do {
        cnt += sortable(p, n, k);
    } while (next_permutation(p, n));
    return cnt;
}

int main(void)
{
    /* 1) 작은 N에서 DP와 완전 탐색이 일치하는지 확인 */
    int ok = 1;
    for (int n = 1; n <= 8; n++) {
        for (int k = 1; k <= n; k++) {
            if (count_dp(n, k) != count_brute(n, k)) {
                printf("불일치: n=%d k=%d dp=%lld brute=%lld\n",
                       n, k, count_dp(n, k), count_brute(n, k));
                ok = 0;
            }
        }
    }
    printf("N<=8 검증: %s\n\n", ok ? "모두 일치" : "불일치 있음");

    /* 2) N = 15 결과 */
    int n = 15;
    for (int k = 1; k <= n; k++)
        printf("K = %2d : %lld\n", k, count_dp(n, k));

    return 0;
}
```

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

몇 가지는 닫힌 식으로도 맞는지 확인할 수 있습니다.

- **K = 1**: 넣자마자 꺼내야 하므로 이미 정렬된 1, 2, …, 15 하나뿐입니다.
- **K = 2**: 높이 2 이하 딕 경로 수는 2^(N−1)이라 2^14 = 16,384입니다.
- **K = 3**: 피보나치 수 F(2N−1) = F(29) = 514,229입니다.
- **K = 4**: (3^(N−1) + 1) / 2 = (4,782,969 + 1) / 2 = 2,391,485입니다.
- **K = 15**: 제한이 사실상 없으므로 카탈란 수 C(15) = 9,694,845입니다.
- **K = 14**: 카탈란 수에서 스택이 15개까지 차는 경우, 즉 15, 14, …, 1(역순)으로 들어오는 순열 하나만 빠져서 9,694,844입니다.

일반 K에 대해서는 반사 원리로 얻는 식도 있습니다. 이항계수 B(j) = C(30, j)라 할 때

  개수(K) = Σ_k [ B(15 + k(K+2)) − B(14 + k(K+2)) ]  (k는 모든 정수)

이고, 위 표의 값은 이 식으로 계산한 값과도 모두 일치합니다.
