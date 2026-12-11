## 핵심 아이디어

출력이 1, 2, …, N 순서로 정해져 있으면 스택 연산 순서에는 선택의 여지가 없습니다.

- 스택 맨 위가 지금 내보내야 할 수(need)라면 **반드시 꺼내야** 합니다. 꺼내지 않고 다른 수를 위에 쌓으면 그 수 밑에 need가 깔리게 되고, 위의 수는 need가 아니니 꺼낼 수 없어서 막힙니다.
- 맨 위가 need가 아니면 **반드시 다음 수를 넣어야** 합니다.

그래서 정렬 가능한 순열 하나에는 push/pop 순서 하나가 딱 대응되고, 반대로 올바른 push/pop 순서(괄호 문자열, Dyck path) 하나를 정하면 그것으로 정렬되는 입력 순열도 하나로 정해집니다. pop이 일어나는 순서대로 1, 2, 3, …을 붙이면 각 push가 어떤 수였는지 거꾸로 정해지기 때문입니다.

이때 스택에 동시에 들어 있는 수의 최대 개수는 Dyck path의 최고 높이와 같습니다. 따라서

> 용량 K인 스택으로 정렬 가능한 길이 N 순열의 수 = 길이 2N, 높이가 K를 넘지 않는 Dyck path의 수

입니다. K = N이면 제한이 없는 것과 같아서 카탈란 수 C(15) = 9,694,845가 나옵니다.

## C 코드

`count_by_dp`는 위 대응을 이용해 "현재 스택 높이"를 상태로 2N번 push/pop을 진행하는 DP입니다. 시간은 O(N·K)라서 N = 15는 순식간에 끝납니다.
`count_by_brute`는 작은 N에서 모든 순열을 직접 시뮬레이션해 DP 결과가 맞는지 확인하는 용도입니다.

```c
#include <stdio.h>
#include <string.h>

#define MAXN 15

/* 높이가 k 이하인, 길이 2n Dyck path의 개수
   = 용량 k 스택으로 정렬 가능한 길이 n 순열의 개수 */
long long count_by_dp(int n, int k)
{
    long long dp[MAXN + 2], nx[MAXN + 2];

    memset(dp, 0, sizeof dp);
    dp[0] = 1;                         /* 처음엔 스택이 비어 있음 */

    for (int step = 0; step < 2 * n; step++) {
        memset(nx, 0, sizeof nx);
        for (int h = 0; h <= k; h++) {
            if (dp[h] == 0) continue;
            if (h + 1 <= k) nx[h + 1] += dp[h];   /* push */
            if (h > 0)      nx[h - 1] += dp[h];   /* pop  */
        }
        memcpy(dp, nx, sizeof dp);
    }
    return dp[0];                      /* 끝났을 때 스택이 비어 있어야 함 */
}

/* ---------- 검증용: 작은 n에서 모든 순열을 직접 시뮬레이션 ---------- */

static int perm[MAXN];
static int used[MAXN + 1];
static long long brute_cnt[MAXN + 1];  /* brute_cnt[k] : 용량 k로 정렬되는 순열 수 */

/* 순열을 강제된 방법대로 돌려 보고, 필요한 최대 스택 크기를 돌려준다.
   정렬이 아예 불가능하면 -1 */
static int simulate(int n)
{
    int st[MAXN], top = 0, need = 1, maxsz = 0;

    for (int i = 0; i < n; i++) {
        st[top++] = perm[i];
        if (top > maxsz) maxsz = top;
        while (top > 0 && st[top - 1] == need) {
            top--;
            need++;
        }
    }
    return (top == 0) ? maxsz : -1;
}

static void gen(int n, int pos)
{
    if (pos == n) {
        int need = simulate(n);
        if (need != -1)
            for (int k = need; k <= n; k++) brute_cnt[k]++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (used[v]) continue;
        used[v] = 1;
        perm[pos] = v;
        gen(n, pos + 1);
        used[v] = 0;
    }
}

int main(void)
{
    /* 1) 작은 n(1~8)에서 DP와 완전탐색 결과 비교 */
    for (int n = 1; n <= 8; n++) {
        memset(brute_cnt, 0, sizeof brute_cnt);
        gen(n, 0);
        for (int k = 1; k <= n; k++) {
            if (brute_cnt[k] != count_by_dp(n, k)) {
                printf("불일치: n=%d k=%d brute=%lld dp=%lld\n",
                       n, k, brute_cnt[k], count_by_dp(n, k));
                return 1;
            }
        }
    }
    printf("n = 1..8 검증 통과\n\n");

    /* 2) N = 15, K = 1..15 */
    const int N = 15;
    for (int k = 1; k <= N; k++)
        printf("K = %2d : %lld\n", k, count_by_dp(N, k));

    return 0;
}
```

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

## 값이 맞는지 따져 볼 수 있는 지점

- **K = 1**: 스택에 하나만 들어가면 들어오자마자 꺼내야 하므로 이미 정렬된 순열 1, 2, …, 15 하나뿐입니다.
- **K = 2**: 2^(N−1) = 2^14 = 16,384입니다. 높이 2 이하 Dyck path는 "높이 1에서 바로 내려올지, 한 칸 올라갔다 내려올지"를 매번 고르는 구조라 이렇게 나옵니다.
- **K = 3**: 피보나치 수 F(2N−1) = F(29) = 514,229입니다.
- **K = 4**: (3^(N−1) + 1) / 2 = (4,782,969 + 1) / 2 = 2,391,485입니다.
- **K = 14**: 카탈란 수에서 1이 빠집니다. 스택이 15칸 모두 필요한 순열은 15, 14, …, 1(역순) 하나뿐이기 때문입니다.
- **K = 13**: 14칸 이상 필요한 순열이 28개(역순 1개 + 정확히 14칸이 필요한 2N−3 = 27개)라서 9,694,845 − 28 = 9,694,817입니다.
- **K = 15**: 제한이 없으므로 카탈란 수 C(15) = 9,694,845입니다.

참고로 같은 값을 닫힌 식으로도 구할 수 있습니다. 반사 원리(reflection principle)를 쓰면 높이 K 이하 Dyck path 수는

  Σ_j [ C(2N, N + j(K+2)) − C(2N, N + 1 + j(K+2)) ]  (j는 모든 정수)

이고, 위 표는 이 식으로 직접 계산한 값과도 일치합니다.
