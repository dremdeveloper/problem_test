## 핵심 아이디어

수가 들어올 때마다 할 수 있는 일은 두 가지입니다.

- **push**: 들어온 수를 스택에 넣는다
- **pop**: 스택 맨 위의 수를 꺼내 출력한다

출력은 반드시 1, 2, …, N 순서여야 하므로, 어떤 순열이 정렬 가능하다면 그 순열을 정렬하는 push/pop 순서는 **딱 하나로 정해집니다.** 스택 맨 위가 지금 내보내야 할 수와 같을 때 pop하지 않고 다른 수를 push하면, 그 수가 묻혀서 다시는 꺼낼 수 없기 때문입니다. 반대로 올바른 push/pop 순서(괄호 짝이 맞는 순서) 하나를 정하면 그 순서로 정렬되는 순열도 딱 하나 나옵니다.

그래서 "정렬 가능한 순열의 수"는 "push를 위로 한 칸, pop을 아래로 한 칸으로 보는 길이 2N짜리 경로(Dyck 경로)의 수"와 같습니다. 그리고 경로의 최고 높이가 곧 스택에 동시에 들어 있던 수의 최대 개수입니다. 따라서

> 크기 K 스택으로 정렬 가능한 순열의 수 = 높이가 K를 넘지 않는 반길이 N짜리 Dyck 경로의 수

이고, 이것은 `dp[단계][현재 높이]` 하나로 간단히 셀 수 있습니다.

(가정: 문제 설명대로 모든 수는 반드시 스택을 한 번 거쳐야 합니다. 즉 들어온 수를 스택에 넣지 않고 바로 출력하는 동작은 없습니다. 그래서 N, N-1, …, 1 순서로 들어오는 경우는 스택에 N개가 다 쌓여야 하므로 K = N일 때만 가능합니다.)

## C 코드

DP로 답을 구하고, 작은 N에 대해서는 모든 순열을 직접 시뮬레이션해서 DP 결과와 맞는지도 확인하도록 했습니다.

```c
#include <stdio.h>
#include <string.h>

#define MAXN 15

/* 높이가 k 이하인, 반길이 n짜리 Dyck 경로의 수
   = 크기 k 스택으로 정렬 가능한 길이 n 순열의 수 */
long long count_by_dp(int n, int k)
{
    long long dp[2 * MAXN + 1][MAXN + 2];
    memset(dp, 0, sizeof(dp));
    dp[0][0] = 1;

    for (int step = 0; step < 2 * n; step++) {
        for (int h = 0; h <= k; h++) {
            long long cur = dp[step][h];
            if (cur == 0) continue;
            if (h + 1 <= k) dp[step + 1][h + 1] += cur; /* push */
            if (h - 1 >= 0) dp[step + 1][h - 1] += cur; /* pop  */
        }
    }
    return dp[2 * n][0];
}

/* ---------- 검증용: 작은 n에서 모든 순열을 직접 시뮬레이션 ---------- */

/* perm을 크기 k 스택 하나로 1..n 순서로 내보낼 수 있으면 1 */
int sortable(const int *perm, int n, int k)
{
    int stack[MAXN];
    int top = 0;
    int need = 1; /* 다음에 출력해야 할 수 */

    for (int i = 0; i < n; i++) {
        if (top == k) return 0;      /* 넣을 자리가 없음 */
        stack[top++] = perm[i];      /* push */
        while (top > 0 && stack[top - 1] == need) { /* 꺼낼 수 있으면 바로 꺼냄 */
            top--;
            need++;
        }
    }
    return need == n + 1;
}

/* 사전순 다음 순열, 없으면 0 */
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

long long count_by_brute(int n, int k)
{
    int a[MAXN];
    long long cnt = 0;
    for (int i = 0; i < n; i++) a[i] = i + 1;
    do {
        cnt += sortable(a, n, k);
    } while (next_permutation(a, n));
    return cnt;
}

int main(void)
{
    /* 1) 작은 n에서 DP와 완전탐색 결과 비교 */
    for (int n = 1; n <= 8; n++) {
        for (int k = 1; k <= n; k++) {
            long long d = count_by_dp(n, k);
            long long b = count_by_brute(n, k);
            if (d != b) {
                printf("불일치! n=%d k=%d dp=%lld brute=%lld\n", n, k, d, b);
                return 1;
            }
        }
    }
    printf("n <= 8 검증 통과\n\n");

    /* 2) N = 15, K = 1..15 */
    int n = 15;
    for (int k = 1; k <= n; k++) {
        printf("K = %2d : %lld\n", k, count_by_dp(n, k));
    }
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

몇 가지 값은 알려진 공식으로 맞는지 확인할 수 있습니다.

- **K = 1**: 넣자마자 바로 꺼내야 하므로 1, 2, …, 15 한 가지뿐입니다.
- **K = 2**: 높이 2 이하 경로 수는 2^(N-1) = 2^14 = 16,384입니다.
- **K = 3**: 피보나치 수 F(2N-1) = F(29) = 514,229입니다.
- **K = 4**: (3^(N-1) + 1) / 2 = (4,782,969 + 1) / 2 = 2,391,485입니다.
- **K = 15**: 제한이 없는 것과 같으므로 카탈란 수 C(15) = 9,694,845입니다.
- **K = 14**: 15, 14, …, 1 순서 하나만 스택 15칸이 필요하므로 9,694,845 − 1 = 9,694,844입니다.

참고로 일반식으로 쓰면, 높이 K 이하 Dyck 경로 수는 반사 원리로

  Σ_j [ C(2N, N + j(K+2)) − C(2N, N − 1 + j(K+2)) ]  (j는 모든 정수)

로도 구할 수 있고, 위 표는 이 식으로 계산한 값과도 일치합니다.

만약 "들어온 수를 스택에 넣지 않고 바로 출력하는 것"도 허용하는 문제라면, 스택에 실제로 쌓이는 개수가 하나 줄어드는 것과 같아서 답이 한 칸씩 밀립니다. 이때는 위 표의 K+1 행이 답입니다(예: K = 1이면 16,384).
