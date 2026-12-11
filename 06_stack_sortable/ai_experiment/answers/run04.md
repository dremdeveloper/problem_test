## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열을 **스택 정렬 가능 순열(stack-sortable permutation)**이라고 합니다. 이런 순열의 개수는 **카탈란 수(Catalan number)** C(N)과 같습니다.

왜 카탈란 수가 되는지 직관적으로 보면 이렇습니다.

- 순열에서 가장 큰 수 N이 k번째 자리에 있다고 합시다.
- N은 스택에 들어간 뒤, 그보다 작은 수가 모두 출력될 때까지 스택 바닥 쪽에 깔려 있어야 합니다. 그래서 N보다 **앞에 있는 수들은 N이 들어오기 전에 전부 출력**되어야 하고, 앞쪽 k-1개는 반드시 1 ~ k-1이어야 합니다.
- 결국 "앞쪽 k-1개가 스택 정렬 가능"하고 "뒤쪽 N-k개가 스택 정렬 가능"하면 전체가 정렬 가능합니다.

따라서 점화식은 다음과 같습니다.

```
C(0) = 1
C(n) = Σ (k = 0 .. n-1) C(k) × C(n-1-k)
```

이것이 정확히 카탈란 수의 점화식입니다. 참고로 이런 순열은 **231 패턴을 포함하지 않는 순열**(231-avoiding permutation)과도 같습니다. (Knuth, TAOCP 1권)

N = 15이면 답은 **C(15) = 9,694,845** 입니다.

## C 코드 (DP로 카탈란 수 계산)

```c
#include <stdio.h>

int main(void) {
    int n = 15;
    long long dp[16] = {0};

    dp[0] = 1;
    for (int i = 1; i <= n; i++) {
        dp[i] = 0;
        for (int k = 0; k < i; k++) {
            dp[i] += dp[k] * dp[i - 1 - k];
        }
    }

    printf("N = %d일 때 스택 정렬 가능한 순열의 개수: %lld\n", n, dp[n]);
    return 0;
}
```

출력:

```
N = 15일 때 스택 정렬 가능한 순열의 개수: 9694845
```

## (참고) 작은 N에서 직접 시뮬레이션으로 검증하는 코드

15!은 약 1.3조 개라서 모든 순열을 직접 시뮬레이션하는 것은 현실적이지 않습니다. 대신 작은 N(예: 1 ~ 9)에서 모든 순열을 만들어 실제로 스택으로 정렬해 보고, 위의 카탈란 수와 같은지 확인할 수 있습니다.

스택 정렬은 탐욕적으로 하면 됩니다. 수가 들어올 때마다 "스택 맨 위가 지금 출력해야 할 수(expected)이면 계속 꺼내고", 그다음 새 수를 넣습니다. 마지막에 스택에 남은 것을 모두 꺼냈을 때 1, 2, ..., N 순서로 나왔으면 정렬 가능입니다.

```c
#include <stdio.h>

#define MAXN 10

int perm[MAXN];
int used[MAXN + 1];
long long count;

/* 스택 하나로 오름차순 출력이 가능한지 검사 */
int is_stack_sortable(int n) {
    int stack[MAXN];
    int top = -1;
    int expected = 1;

    for (int i = 0; i < n; i++) {
        /* 스택 맨 위가 다음에 나가야 할 수면 먼저 꺼낸다 */
        while (top >= 0 && stack[top] == expected) {
            top--;
            expected++;
        }
        /* 스택 맨 위보다 큰 수를 위에 올리면 작은 수가 깔려서 영영 못 나온다 */
        if (top >= 0 && stack[top] < perm[i]) {
            return 0;
        }
        stack[++top] = perm[i];
    }
    while (top >= 0) {
        if (stack[top] != expected) return 0;
        top--;
        expected++;
    }
    return 1;
}

void gen(int depth, int n) {
    if (depth == n) {
        if (is_stack_sortable(n)) count++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = 1;
            perm[depth] = v;
            gen(depth + 1, n);
            used[v] = 0;
        }
    }
}

int main(void) {
    for (int n = 1; n <= 9; n++) {
        count = 0;
        gen(0, n);
        printf("N = %d: %lld\n", n, count);
    }
    return 0;
}
```

예상 출력:

```
N = 1: 1
N = 2: 2
N = 3: 5
N = 4: 14
N = 5: 42
N = 6: 132
N = 7: 429
N = 8: 1430
N = 9: 4862
```

카탈란 수 1, 2, 5, 14, 42, 132, 429, 1430, 4862와 정확히 일치하므로, 같은 규칙으로 N = 15일 때는 **9,694,845개**입니다.
