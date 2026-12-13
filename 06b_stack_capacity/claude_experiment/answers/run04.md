## 핵심 아이디어

정렬 가능한 순열 하나하나를 **push/pop 연산 순서**와 1:1로 대응시킬 수 있습니다.

- 출력은 항상 1, 2, …, N으로 고정입니다. 그래서 push/pop 순서(길이 2N, push N번, pop N번)가 정해지면 입력 순열도 하나로 정해집니다.
- 반대로 정렬 가능한 순열마다 가능한 연산 순서는 딱 하나입니다. "스택 맨 위가 지금 내보내야 할 수이면 바로 pop, 아니면 다음 입력을 push"하는 방법 말고는 성공하는 방법이 없기 때문입니다.
- 이때 스택에 동시에 들어 있는 개수의 최댓값은, push를 위로(U), pop을 아래로(D) 그린 경로의 최고 높이와 같습니다.

따라서 **용량 K인 스택으로 정렬 가능한 순열의 수 = 반길이 N인 디크 경로(Dyck path) 중 높이가 K 이하인 경로의 수**입니다. K가 충분히 크면(K ≥ N) 카탈랑 수 C(N)가 됩니다.

이 값은 "지금까지 push한 개수, 현재 스택 높이"를 상태로 두는 간단한 DP로 구할 수 있습니다.

> 문제 그대로, 들어온 수는 반드시 스택에 한 번 넣었다가 꺼내는 모델로 계산했습니다. 만약 들어온 수를 스택에 넣지 않고 바로 출력하는 것도 허용한다면, 용량 K인 이 모델은 위 계산의 K+1과 같은 값이 됩니다.

## C 코드

```c
#include <stdio.h>
#include <string.h>

#define N 15

/* 반길이 n, 높이 k 이하인 디크 경로 수 */
long long count_dyck_bounded(int n, int k)
{
    long long dp[N + 2], next[N + 2];
    int step, h;

    memset(dp, 0, sizeof(dp));
    dp[0] = 1;                         /* 시작: 스택 높이 0 */

    for (step = 0; step < 2 * n; step++) {
        memset(next, 0, sizeof(next));
        for (h = 0; h <= k; h++) {
            if (dp[h] == 0) continue;
            if (h + 1 <= k) next[h + 1] += dp[h];   /* push */
            if (h - 1 >= 0) next[h - 1] += dp[h];   /* pop  */
        }
        memcpy(dp, next, sizeof(dp));
    }
    return dp[0];                      /* 끝: 스택이 비어 있어야 함 */
}

/* ---------- 작은 N에서 직접 시뮬레이션으로 검증하는 부분 ---------- */

/* 용량 k인 스택으로 perm[0..n-1]을 오름차순 정렬할 수 있으면 1 */
int sortable(const int *perm, int n, int k)
{
    int stack[N + 1], top = 0, need = 1, i;

    for (i = 0; i < n; i++) {
        if (top == k) return 0;        /* 넣을 자리가 없음 */
        stack[top++] = perm[i];
        while (top > 0 && stack[top - 1] == need) {
            top--;
            need++;
        }
    }
    return need == n + 1;
}

/* 사전순 다음 순열. 마지막 순열이면 0 */
int next_permutation(int *a, int n)
{
    int i = n - 2, j, t;

    while (i >= 0 && a[i] >= a[i + 1]) i--;
    if (i < 0) return 0;
    j = n - 1;
    while (a[j] <= a[i]) j--;
    t = a[i]; a[i] = a[j]; a[j] = t;
    for (i = i + 1, j = n - 1; i < j; i++, j--) {
        t = a[i]; a[i] = a[j]; a[j] = t;
    }
    return 1;
}

long long brute_force(int n, int k)
{
    int perm[N], i;
    long long cnt = 0;

    for (i = 0; i < n; i++) perm[i] = i + 1;
    do {
        cnt += sortable(perm, n, k);
    } while (next_permutation(perm, n));
    return cnt;
}

int main(void)
{
    int n, k;

    /* 1) n = 1..8에서 DP와 전수 조사 결과가 같은지 확인 */
    for (n = 1; n <= 8; n++)
        for (k = 1; k <= n; k++)
            if (count_dyck_bounded(n, k) != brute_force(n, k))
                printf("불일치: n=%d k=%d\n", n, k);

    /* 2) N = 15, K = 1..15 결과 출력 */
    for (k = 1; k <= N; k++)
        printf("K = %2d : %lld\n", k, count_dyck_bounded(N, k));

    return 0;
}
```

15! ≈ 1.3조라서 N = 15를 전수 조사하는 건 현실적이지 않습니다. 그래서 N = 15는 DP로 계산하고, 전수 조사는 N ≤ 8에서 DP가 맞는지 확인하는 용도로만 씁니다.

## 결과 (N = 15)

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

## 검산 포인트

몇 개는 알려진 공식과 맞춰 볼 수 있습니다.

- **K = 1**: 넣자마자 바로 빼야 하니 1, 2, …, 15 하나뿐입니다. → 1
- **K = 2**: 높이 2 이하 디크 경로 수는 2^(N−1)입니다. 2^14 = 16,384
- **K = 3**: 피보나치 수 F(2N−1) = F(29) = 514,229
- **K = 4**: (3^(N−1) + 1) / 2 = (4,782,969 + 1) / 2 = 2,391,485
- **K = 15**: 제한이 없는 것과 같으니 카탈랑 수 C(15) = 9,694,845
- **K = 14**: 스택에 15개가 동시에 있어야 하는 경우는 다 넣고 나서 다 빼는 경우 하나, 즉 입력이 15, 14, …, 1일 때뿐입니다. 그래서 C(15) − 1 = 9,694,844

반사 원리로 닫힌 식도 쓸 수 있습니다. 높이 K 이하 디크 경로 수는

  D(N, K) = Σ_j [ C(2N, N + j(K+2)) − C(2N, N + j(K+2) + 1) ]

이고, 위 표는 이 식으로 계산한 값과도 같습니다.
