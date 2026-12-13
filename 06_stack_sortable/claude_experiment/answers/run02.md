## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열을 **스택 정렬 가능 순열(stack-sortable permutation)**이라고 합니다. 이 순열은 크누스(Knuth)가 보였듯이 **231 패턴을 포함하지 않는 순열**과 같고, 그 개수는 **카탈랑 수(Catalan number)** C(N)입니다.

### 왜 카탈랑 수인가?

입력 순열에서 가장 큰 수 N의 위치를 생각해 봅시다.

- N이 들어오면, N보다 먼저 출력되어야 하는 수(1 ~ N-1)는 N이 스택에 들어가기 전에 모두 스택에서 빠져나가 있어야 합니다. 그렇지 않으면 N이 그 수들을 덮어서 꺼낼 수 없게 됩니다.
- 따라서 N **앞쪽**에 있는 수들은 N **뒤쪽**에 있는 수들보다 모두 작아야 하고, 앞쪽 부분과 뒤쪽 부분은 각각 독립적으로 스택 정렬이 가능해야 합니다.

N 앞에 k개의 수가 있다면 앞쪽은 1~k, 뒤쪽은 k+1~N-1이 되므로

```
C(0) = 1
C(n) = Σ_{k=0}^{n-1} C(k) × C(n-1-k)
```

라는 카탈랑 점화식이 그대로 나옵니다.

## C 코드

```c
#include <stdio.h>

int main(void) {
    int n = 15;
    long long dp[16] = {0};

    dp[0] = 1;
    for (int i = 1; i <= n; i++) {
        dp[i] = 0;
        /* 가장 큰 수 i 앞에 k개, 뒤에 i-1-k개 */
        for (int k = 0; k < i; k++) {
            dp[i] += dp[k] * dp[i - 1 - k];
        }
    }

    printf("N = %d 일 때 스택 정렬 가능한 순열의 개수: %lld\n", n, dp[n]);
    return 0;
}
```

### 실행 결과

```
N = 15 일 때 스택 정렬 가능한 순열의 개수: 9694845
```

## 참고: 작은 N에서 직접 검증하는 코드

점화식이 맞는지 의심된다면, 작은 N에 대해 모든 순열을 만들어 실제로 스택 시뮬레이션을 돌려 보면 됩니다. (N = 15는 15! ≈ 1.3조 개라서 완전 탐색은 현실적으로 불가능하고, 위의 DP 방식을 써야 합니다.)

```c
#include <stdio.h>

int perm[16], used[16];
int n;
long long cnt;

/* 그리디: 다음에 출력할 수가 스택 top이면 꺼내고, 아니면 입력을 push */
int sortable(void) {
    int stack[16], top = 0;
    int next = 1;
    for (int i = 0; i < n; i++) {
        stack[top++] = perm[i];
        while (top > 0 && stack[top - 1] == next) {
            top--;
            next++;
        }
    }
    return next == n + 1;
}

void gen(int depth) {
    if (depth == n) {
        if (sortable()) cnt++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = 1;
            perm[depth] = v;
            gen(depth + 1);
            used[v] = 0;
        }
    }
}

int main(void) {
    for (n = 1; n <= 9; n++) {
        cnt = 0;
        gen(0);
        printf("N = %d : %lld\n", n, cnt);
    }
    return 0;
}
```

출력은 1, 2, 5, 14, 42, 132, 429, 1430, 4862로 카탈랑 수와 일치합니다.

## 정리

| N | 개수 (카탈랑 수) |
|---|---|
| 1 | 1 |
| 5 | 42 |
| 10 | 16796 |
| 15 | **9694845** |

즉, **N = 15일 때 스택 하나로 정렬 가능한 순열은 9,694,845개**입니다. 닫힌 식으로는 C(15) = (1/16) × C(30, 15) = 155117520 / 16 = 9694845로도 확인할 수 있습니다.
