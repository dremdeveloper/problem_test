# 스택 하나로 정렬할 수 있는 순열의 개수 (N = 15)

## 핵심 아이디어

스택 하나로 정렬 가능한 순열(stack-sortable permutation)은 잘 알려진 문제입니다.

- 어떤 순열이 스택 하나로 정렬 가능하려면, **231 패턴**을 포함하지 않아야 합니다.
  즉 인덱스 i < j < k 에 대해 `p[k] < p[i] < p[j]` 인 세 수가 있으면 정렬이 불가능합니다.
- 231 패턴을 피하는 길이 N 순열의 개수는 **카탈랑 수 C(N)** 입니다.

### 왜 카탈랑 수인가?

순열에서 가장 큰 수 N의 위치를 기준으로 생각해 봅니다.
N이 k번째 위치(1-indexed)에 있다고 하면,

- N 앞에 있는 k-1개의 수는 모두 N보다 먼저 출력되어야 합니다. N을 스택에 넣는 순간 그 아래 깔린 수는 N이 빠질 때까지 나올 수 없으므로, N 앞의 수들은 N을 넣기 전에 모두 출력이 끝나야 합니다. 따라서 N 앞의 수들은 **1 ~ k-1** 이어야 하고,
- N 뒤의 수들은 **k ~ N-1** 이어야 합니다.
- 앞부분과 뒷부분은 각각 독립적으로 스택 정렬 가능해야 합니다.

그래서 점화식은 다음과 같습니다.

```
C(0) = 1
C(n) = sum_{k=0}^{n-1} C(k) * C(n-1-k)
```

이것이 바로 카탈랑 수의 점화식입니다.

## C 코드

15! 은 약 1.3조라서 모든 순열을 다 만들어 보는 완전 탐색은 현실적이지 않습니다. 대신 위 점화식으로 DP를 돌립니다. 작은 N에 대해서는 실제로 스택 시뮬레이션을 하는 완전 탐색으로 결과가 맞는지 검증하는 코드도 함께 넣었습니다.

```c
#include <stdio.h>
#include <stdbool.h>

#define MAXN 15

/* ---------- 1. 카탈랑 수 DP ---------- */
long long catalan_dp(int n) {
    long long C[MAXN + 1] = {0};
    C[0] = 1;
    for (int i = 1; i <= n; i++) {
        C[i] = 0;
        for (int k = 0; k < i; k++) {
            C[i] += C[k] * C[i - 1 - k];
        }
    }
    return C[n];
}

/* ---------- 2. 검증용: 실제 스택 시뮬레이션 + 완전 탐색 ---------- */
/* 순열 p[0..n-1]이 스택 하나로 오름차순 출력 가능한지 확인 */
bool stack_sortable(const int *p, int n) {
    int stack[MAXN];
    int top = 0;
    int need = 1;               /* 다음에 출력해야 할 수 */

    for (int i = 0; i < n; i++) {
        stack[top++] = p[i];    /* 들어온 수를 스택에 넣음 */
        while (top > 0 && stack[top - 1] == need) {
            top--;              /* 맨 위가 출력할 차례면 꺼냄 */
            need++;
        }
    }
    return need == n + 1;       /* 모두 출력됐으면 성공 */
}

int perm[MAXN];
bool used[MAXN + 1];
long long brute_count;

void dfs(int depth, int n) {
    if (depth == n) {
        if (stack_sortable(perm, n)) brute_count++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = true;
            perm[depth] = v;
            dfs(depth + 1, n);
            used[v] = false;
        }
    }
}

long long brute_force(int n) {
    brute_count = 0;
    for (int i = 0; i <= n; i++) used[i] = false;
    dfs(0, n);
    return brute_count;
}

int main(void) {
    /* 작은 N에서 DP와 완전 탐색 결과가 같은지 확인 */
    printf("검증 (N = 1 ~ 9)\n");
    for (int n = 1; n <= 9; n++) {
        long long a = catalan_dp(n);
        long long b = brute_force(n);
        printf("N = %2d : DP = %8lld, 완전탐색 = %8lld %s\n",
               n, a, b, (a == b) ? "OK" : "MISMATCH");
    }

    /* 본 문제 */
    int N = 15;
    printf("\nN = %d 일 때 스택 하나로 정렬 가능한 순열의 개수: %lld\n",
           N, catalan_dp(N));
    return 0;
}
```

### 정렬 가능 여부 판정에 대해

`stack_sortable` 함수는 탐욕적으로 동작합니다. 수가 들어오면 일단 스택에 넣고, 스택 맨 위가 지금 출력해야 할 수(`need`)이면 바로 꺼냅니다. 출력할 수 있을 때 미루는 것은 절대 이득이 없으므로, 이 탐욕 전략으로 정렬이 안 되면 다른 어떤 방법으로도 안 됩니다.

## 결과

카탈랑 수는 다음과 같이 증가합니다.

| N | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C(N) | 1 | 2 | 5 | 14 | 42 | 132 | 429 | 1430 | 4862 | 16796 | 58786 | 208012 | 742900 | 2674440 | 9694845 |

따라서 **N = 15일 때 답은 9,694,845** 입니다.

참고로 닫힌 형태로는 `C(n) = (2n)! / ((n+1)! * n!)` = `C(2n, n) / (n+1)` 로도 구할 수 있습니다. N = 15면 C(30, 15) = 155,117,520 이고, 이를 16으로 나누면 9,694,845가 됩니다.
