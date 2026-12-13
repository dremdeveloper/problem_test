## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열을 **stack-sortable permutation**이라고 부릅니다. 이런 순열의 개수는 잘 알려진 대로 **카탈랑 수(Catalan number)** C_N 입니다.

왜 카탈랑 수가 되는지 간단히 보면 다음과 같습니다.

- 정렬이 성공하려면 각 수마다 push 한 번, pop 한 번이 일어나고, 출력은 반드시 1, 2, ..., N 순서여야 합니다.
- 따라서 "어떤 순열을 넣었을 때 정렬이 되는가"는 "push/pop 연산 순서(괄호 짝이 맞는 문자열)" 하나와 1:1로 대응합니다. 출력 순서가 고정되어 있으니 push/pop 순서만 정해지면 입력 순열이 하나로 결정되고, 반대로 정렬 가능한 순열이면 그리디(필요한 수가 스택 위에 있으면 바로 pop)로 push/pop 순서가 하나로 정해지기 때문입니다.
- 길이 2N이고 짝이 맞는 괄호 문자열의 개수는 C_N 입니다.

(동치로, 패턴 231을 포함하지 않는 순열의 개수와 같습니다.)

카탈랑 수 점화식은 다음과 같습니다.

```
C_0 = 1
C_n = Σ_{i=0}^{n-1} C_i * C_{n-1-i}
```

N = 15면 C_15 = **9,694,845** 입니다.

## C 코드

점화식으로 바로 구하는 코드와, 작은 N에서 실제로 순열을 전부 만들어 스택 시뮬레이션으로 검증하는 코드를 같이 넣었습니다. 15!은 약 1.3조라 완전 탐색은 현실적이지 않으므로, 검증은 N ≤ 9 정도에서만 돌립니다.

```c
#include <stdio.h>
#include <stdbool.h>

#define MAXN 20

/* 카탈랑 수 DP로 계산 */
long long catalan(int n) {
    long long c[MAXN + 1] = {0};
    c[0] = 1;
    for (int k = 1; k <= n; k++) {
        c[k] = 0;
        for (int i = 0; i < k; i++) {
            c[k] += c[i] * c[k - 1 - i];
        }
    }
    return c[n];
}

/* ---------- 검증용: 작은 N에서 완전 탐색 ---------- */

/* 순열 p[0..n-1]이 스택 하나로 정렬되는지 그리디로 확인 */
bool stack_sortable(const int *p, int n) {
    int stack[MAXN];
    int top = 0;
    int need = 1;            /* 다음에 출력해야 할 수 */

    for (int i = 0; i < n; i++) {
        stack[top++] = p[i];
        while (top > 0 && stack[top - 1] == need) {
            top--;
            need++;
        }
    }
    return need == n + 1;    /* 1..n을 모두 순서대로 출력했으면 성공 */
}

int perm[MAXN];
bool used[MAXN + 1];
long long brute_count;

void gen(int depth, int n) {
    if (depth == n) {
        if (stack_sortable(perm, n)) brute_count++;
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

long long brute(int n) {
    brute_count = 0;
    for (int i = 0; i <= n; i++) used[i] = false;
    gen(0, n);
    return brute_count;
}

int main(void) {
    /* 작은 N에서 완전 탐색 결과와 카탈랑 수가 같은지 확인 */
    for (int n = 1; n <= 9; n++) {
        long long b = brute(n);
        long long c = catalan(n);
        printf("N=%d  brute=%lld  catalan=%lld  %s\n",
               n, b, c, (b == c) ? "OK" : "MISMATCH");
    }

    int N = 15;
    printf("\nN = %d 일 때 스택 하나로 정렬 가능한 순열의 개수: %lld\n",
           N, catalan(N));
    return 0;
}
```

### 예상 출력

```
N=1  brute=1  catalan=1  OK
N=2  brute=2  catalan=2  OK
N=3  brute=5  catalan=5  OK
N=4  brute=14  catalan=14  OK
N=5  brute=42  catalan=42  OK
N=6  brute=132  catalan=132  OK
N=7  brute=429  catalan=429  OK
N=8  brute=1430  catalan=1430  OK
N=9  brute=4862  catalan=4862  OK

N = 15 일 때 스택 하나로 정렬 가능한 순열의 개수: 9694845
```

## 정리

- 그리디 판정: 수를 하나씩 push 하고, 스택 맨 위가 "다음에 내보낼 수"이면 계속 pop 합니다. 끝까지 갔을 때 1..N을 다 내보냈으면 정렬 가능한 순열입니다.
- 개수는 카탈랑 수 C_N 이고, **N = 15이면 9,694,845개**입니다.
- 참고로 `long long`으로는 C_35 근처까지 오버플로 없이 계산할 수 있으니, N을 더 키울 때는 그 점만 주의하면 됩니다.
