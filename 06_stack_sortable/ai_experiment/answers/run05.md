## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열을 **stack-sortable permutation**이라고 하는데, 이 순열의 개수는 잘 알려진 대로 **카탈란 수(Catalan number)** `C_N`과 같습니다.

이유를 간단히 보면 다음과 같습니다.

- 출력은 반드시 1, 2, ..., N 순서여야 합니다.
- 입력에서 가장 큰 수 N의 위치를 생각해 봅시다. N은 맨 마지막에 출력되어야 하므로, N이 스택에 들어가는 순간 그 앞에 들어온 수들은 모두 이미 출력되어 있어야 합니다(N 밑에 깔리면 N보다 먼저 꺼낼 수 없기 때문).
- 따라서 N 앞에 있는 수들은 정확히 `1 ~ k`, N 뒤에 있는 수들은 `k+1 ~ N-1`이어야 하고, 앞부분과 뒷부분이 각각 독립적으로 스택 정렬 가능해야 합니다.
- 이를 점화식으로 쓰면

```
S(0) = 1
S(n) = Σ_{k=0}^{n-1} S(k) * S(n-1-k)
```

이고, 이것이 바로 카탈란 수의 점화식입니다. (같은 말로, 패턴 231을 포함하지 않는 순열의 개수이기도 합니다.)

N = 15일 때 답은 **C_15 = 9,694,845** 입니다.

## C 코드 (점화식 DP)

```c
#include <stdio.h>

int main(void) {
    int N = 15;
    long long S[32] = {0};

    S[0] = 1;
    for (int n = 1; n <= N; n++) {
        S[n] = 0;
        for (int k = 0; k < n; k++) {
            S[n] += S[k] * S[n - 1 - k];
        }
    }

    printf("N = %d 일 때 스택 하나로 정렬 가능한 순열의 개수: %lld\n", N, S[N]);
    return 0;
}
```

출력:

```
N = 15 일 때 스택 하나로 정렬 가능한 순열의 개수: 9694845
```

## (참고) 작은 N에서 직접 시뮬레이션으로 검증하는 코드

카탈란 수가 맞는지 의심스럽다면, 작은 N에 대해 모든 순열을 만들어 실제로 스택 정렬을 시뮬레이션해 볼 수 있습니다. 시뮬레이션은 탐욕적으로 하면 됩니다. 다음에 출력해야 할 수가 스택 맨 위에 있으면 무조건 꺼내고, 아니면 다음 입력을 넣습니다. 이 방법으로 정렬되지 않으면 어떤 방법으로도 정렬되지 않습니다.

```c
#include <stdio.h>
#include <stdbool.h>

#define MAXN 10

int perm[MAXN];
bool used[MAXN + 1];
long long cnt = 0;

bool stack_sortable(int n) {
    int st[MAXN], top = 0;
    int need = 1;
    for (int i = 0; i < n; i++) {
        st[top++] = perm[i];
        while (top > 0 && st[top - 1] == need) {
            top--;
            need++;
        }
    }
    return need == n + 1;
}

void gen(int depth, int n) {
    if (depth == n) {
        if (stack_sortable(n)) cnt++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = true;
            perm[depth] = v;
            gen(depth + 1, n);
            used[v] = false;
        }
    }
}

int main(void) {
    for (int n = 1; n <= 9; n++) {
        cnt = 0;
        gen(0, n);
        printf("N = %d : %lld\n", n, cnt);
    }
    return 0;
}
```

이 코드는 1, 2, 5, 14, 42, 132, 429, 1430, 4862 를 출력해서 카탈란 수와 일치하는 것을 확인할 수 있습니다. N = 15는 순열이 15! ≈ 1.3조 개라서 완전 탐색은 현실적이지 않으니, 실제 답은 위의 DP 코드로 구하면 됩니다.
