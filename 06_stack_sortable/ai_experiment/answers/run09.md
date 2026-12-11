## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열을 **스택 정렬 가능 순열(stack-sortable permutation)** 이라고 합니다. 이 문제는 커누스(Knuth)가 『The Art of Computer Programming』에서 다룬 것으로, 다음 두 가지가 알려져 있습니다.

1. 순열이 스택 하나로 정렬 가능하다는 것은 **231 패턴을 포함하지 않는다**는 것과 같습니다.
   (i < j < k 인 위치에서 `a[k] < a[i] < a[j]` 꼴이 나타나면 정렬이 불가능합니다.)
2. 길이 N인 순열 중 231 패턴이 없는 순열의 개수는 **카탈란 수 C(N)** 입니다.

### 왜 카탈란 수인가

순열에서 가장 큰 수 N의 위치를 생각해 봅시다. N이 k+1번째 자리에 있다고 하면

- N이 스택에 들어가면, N보다 앞에서 들어온 수들은 N이 들어가기 전에 모두 출력되어 있어야 합니다. (N은 마지막에야 출력되므로 그 아래 깔린 수는 영영 못 나옵니다.)
- 따라서 N 앞의 k개는 1..k, N 뒤의 N-1-k개는 k+1..N-1 이어야 하고,
- 앞부분과 뒷부분이 각각 스택 정렬 가능해야 합니다.

그래서 점화식은

```
C(0) = 1
C(n) = Σ_{k=0}^{n-1} C(k) * C(n-1-k)
```

이고, 이것이 바로 카탈란 수의 점화식입니다.

N = 15이면 15! ≈ 1.3조 개의 순열을 다 만들어 시뮬레이션하는 것은 현실적으로 너무 느리므로, 점화식으로 계산하는 것이 맞습니다.

## C 코드 (DP로 카탈란 수 계산)

```c
#include <stdio.h>

int main(void) {
    int n = 15;
    long long dp[16] = {0};

    dp[0] = 1;
    for (int i = 1; i <= n; i++) {
        for (int k = 0; k < i; k++) {
            dp[i] += dp[k] * dp[i - 1 - k];
        }
    }

    printf("N = %d 일 때 스택 정렬 가능한 순열의 개수: %lld\n", n, dp[n]);
    return 0;
}
```

출력:

```
N = 15 일 때 스택 정렬 가능한 순열의 개수: 9694845
```

참고로 N이 커지면 값이 빠르게 커지므로 `long long`을 썼습니다. `long long`으로는 N = 35 정도까지 안전합니다.

## (검증용) 작은 N에서 직접 시뮬레이션하는 코드

점화식이 맞는지 의심스럽다면, 작은 N에서 모든 순열을 만들어 실제로 스택에 넣고 빼 보면서 세어 볼 수 있습니다. 탐욕적으로 "다음에 출력해야 할 수가 스택 맨 위에 있으면 바로 꺼내고, 아니면 넣는다"로 시뮬레이션하면 됩니다.

```c
#include <stdio.h>

#define MAXN 10

int n;
int perm[MAXN];
int used[MAXN + 1];
long long count = 0;

/* 순열 perm이 스택 하나로 정렬 가능한지 판정 */
int sortable(void) {
    int stack[MAXN];
    int top = -1;
    int need = 1;  /* 다음에 출력해야 할 수 */

    for (int i = 0; i < n; i++) {
        stack[++top] = perm[i];
        while (top >= 0 && stack[top] == need) {
            top--;
            need++;
        }
    }
    return need == n + 1;
}

void gen(int depth) {
    if (depth == n) {
        if (sortable()) count++;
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
        count = 0;
        gen(0);
        printf("N = %d : %lld\n", n, count);
    }
    return 0;
}
```

출력:

```
N = 1 : 1
N = 2 : 2
N = 3 : 5
N = 4 : 14
N = 5 : 42
N = 6 : 132
N = 7 : 429
N = 8 : 1430
N = 9 : 4862
```

1, 2, 5, 14, 42, ... 로 카탈란 수와 정확히 일치하는 것을 확인할 수 있습니다.

## 정리

- 스택 하나로 정렬 가능한 순열 = 231 패턴이 없는 순열
- 개수 = 카탈란 수 C(N) = (2N)! / ((N+1)! N!)
- **N = 15일 때 답은 9,694,845개**입니다.
