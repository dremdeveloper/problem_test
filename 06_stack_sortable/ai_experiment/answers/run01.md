## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열(stack-sortable permutation)의 개수는 **카탈랑 수(Catalan number)** 와 같습니다. 이건 커누스(Knuth)가 『The Art of Computer Programming』에서 보인 유명한 결과로, 스택 하나로 정렬 가능한 순열은 정확히 **231 패턴을 피하는 순열**입니다. 즉 `i < j < k` 인 위치에서 `p[k] < p[i] < p[j]` 꼴(가운데가 가장 크고, 마지막이 가장 작은 꼴)이 없는 순열입니다.

### 왜 카탈랑 수인가

순열에서 가장 큰 수 N이 위치 k에 있다고 해 봅시다.

- N은 마지막에 출력되어야 하므로, N이 스택에 들어가기 전에 N 앞에 있던 수들은 **전부** 이미 출력되어 있어야 합니다. (N이 스택에 들어간 뒤에는 N 아래 깔린 수를 꺼낼 수 없으니까요.)
- 그러려면 N 앞쪽 수들이 N 뒤쪽 수들보다 모두 작아야 하고, 앞쪽 부분과 뒤쪽 부분이 각각 따로 스택 정렬 가능해야 합니다.

그래서 N 앞에 k개, 뒤에 N-1-k개가 오는 경우를 모두 더하면

```
C(0) = 1
C(n) = Σ_{k=0}^{n-1} C(k) * C(n-1-k)
```

라는 카탈랑 수 점화식이 그대로 나옵니다. 닫힌 식으로는 `C(n) = (2n)! / ((n+1)! * n!)` 입니다.

N = 15이면 답은 **C(15) = 9,694,845** 입니다.

## C 코드 (DP로 카탈랑 수 계산)

```c
#include <stdio.h>

int main(void) {
    int n = 15;
    long long C[32] = {0};

    C[0] = 1;
    for (int i = 1; i <= n; i++) {
        C[i] = 0;
        for (int k = 0; k < i; k++) {
            C[i] += C[k] * C[i - 1 - k];
        }
    }

    printf("N = %d 일 때 스택 하나로 정렬 가능한 순열의 개수: %lld\n", n, C[n]);
    return 0;
}
```

출력:

```
N = 15 일 때 스택 하나로 정렬 가능한 순열의 개수: 9694845
```

## (참고) 작은 N에서 직접 검증하는 코드

카탈랑 수라는 게 미덥지 않다면, 작은 N에 대해 모든 순열을 만들어 실제로 스택 정렬을 시뮬레이션해서 세어 볼 수 있습니다. 15! ≈ 1.3조라서 N = 15를 전부 돌리는 건 현실적이지 않지만, N ≤ 10 정도면 금방 끝나고 카탈랑 수(1, 2, 5, 14, 42, 132, 429, 1430, 4862, 16796)와 일치하는 걸 확인할 수 있습니다.

```c
#include <stdio.h>

#define MAXN 12

int perm[MAXN];
int used[MAXN + 1];
int n;
long long cnt;

/* 탐욕적으로 시뮬레이션: 다음에 내보내야 할 수(want)가 스택 top이면 꺼내고,
   아니면 다음 입력을 넣는다. 입력이 다 떨어졌는데 top이 want가 아니면 실패. */
int stack_sortable(void) {
    int st[MAXN];
    int top = 0;
    int want = 1;

    for (int i = 0; i < n; i++) {
        st[top++] = perm[i];
        while (top > 0 && st[top - 1] == want) {
            top--;
            want++;
        }
    }
    return want == n + 1;
}

void gen(int depth) {
    if (depth == n) {
        if (stack_sortable()) cnt++;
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
    for (n = 1; n <= 10; n++) {
        cnt = 0;
        gen(0);
        printf("N = %2d : %lld\n", n, cnt);
    }
    return 0;
}
```

탐욕 시뮬레이션이 맞는 이유는, 스택 top이 지금 내보내야 할 수라면 바로 꺼내는 것이 항상 손해가 없고, 그렇지 않으면 꺼내 봐야 오름차순이 깨지므로 넣는 것 말고 선택지가 없기 때문입니다.

## 정리

- 스택 하나로 정렬 가능한 순열 = 231 패턴을 피하는 순열
- 그 개수 = 카탈랑 수 C(N)
- N = 15 → **9,694,845**
