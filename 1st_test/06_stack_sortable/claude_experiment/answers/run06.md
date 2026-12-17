## 답: 9,694,845개

스택 하나로 정렬할 수 있는 순열(stack-sortable permutation)의 개수는 **카탈란 수(Catalan number)** C_N과 같습니다. N = 15이면

C_15 = 9,694,845

입니다.

---

### 왜 카탈란 수인가

스택 하나로 정렬할 수 있는 순열은 정확히 **231 패턴을 피하는 순열**입니다(Knuth, TAOCP 1권). 즉 `i < j < k` 이면서 `p[k] < p[i] < p[j]`인 세 위치가 없어야 합니다.

직관적으로 보면 이렇습니다. 출력은 1, 2, 3, ... 순서여야 하므로, 정렬 과정은 "push"와 "pop"을 각각 N번씩 하는 연산열로 표현됩니다. 이때 어느 시점에서든 pop 횟수가 push 횟수를 넘으면 안 됩니다. 그리고 출력이 오름차순으로 고정되어 있으므로, 유효한 push/pop 연산열 하나가 정렬 가능한 입력 순열 하나에 정확히 대응합니다. 이런 연산열(올바른 괄호열)의 개수가 바로 카탈란 수입니다.

점화식으로도 설명할 수 있습니다. 순열에서 가장 큰 수 N의 위치를 k라고 하면, N은 스택에 들어간 뒤 가장 마지막까지 빠질 수 없으므로 N 앞에 있는 수들은 N이 들어오기 전에 모두 출력되어야 합니다. 따라서 N 앞의 k-1개는 1..k-1로 이루어진 정렬 가능한 순열이어야 하고, N 뒤의 N-k개도 그 자체로 정렬 가능해야 합니다.

C_0 = 1,  C_n = Σ_{j=0}^{n-1} C_j × C_{n-1-j}

---

### C 코드

```c
#include <stdio.h>

int main(void) {
    int n = 15;
    long long c[16] = {0};

    c[0] = 1;
    for (int i = 1; i <= n; i++) {
        c[i] = 0;
        for (int j = 0; j < i; j++) {
            c[i] += c[j] * c[i - 1 - j];
        }
    }

    printf("N = %d: %lld\n", n, c[n]);   /* 9694845 */
    return 0;
}
```

닫힌 식 `C_n = (2n)! / ((n+1)! n!)`을 써도 되지만, 팩토리얼을 그대로 계산하면 30!에서 `long long`이 넘치므로 위처럼 점화식으로 구하는 편이 안전합니다.

---

### (선택) 작은 N에서 직접 시뮬레이션으로 검증하기

15! ≈ 1.3조 개라서 모든 순열을 직접 돌려 보는 건 현실적이지 않습니다. 대신 N이 작을 때 전수 시뮬레이션 결과가 카탈란 수와 일치하는지 확인해 볼 수 있습니다.

시뮬레이션 방법은 탐욕적입니다. 수를 하나 받으면 스택에 넣고, 스택 맨 위가 다음에 출력해야 할 수와 같으면 계속 꺼냅니다. 입력을 다 처리했을 때 스택이 비어 있으면 정렬 가능한 순열입니다.

```c
#include <stdio.h>

#define MAXN 12

int perm[MAXN];
int used[MAXN + 1];
long long cnt;

int sortable(int n) {
    int stack[MAXN], top = 0;
    int need = 1;
    for (int i = 0; i < n; i++) {
        stack[top++] = perm[i];
        while (top > 0 && stack[top - 1] == need) {
            top--;
            need++;
        }
    }
    return top == 0;
}

void gen(int pos, int n) {
    if (pos == n) {
        if (sortable(n)) cnt++;
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = 1;
            perm[pos] = v;
            gen(pos + 1, n);
            used[v] = 0;
        }
    }
}

int main(void) {
    long long c[16] = {1};
    for (int i = 1; i <= 15; i++)
        for (int j = 0; j < i; j++)
            c[i] += c[j] * c[i - 1 - j];

    for (int n = 1; n <= 10; n++) {
        cnt = 0;
        gen(0, n);
        printf("N=%2d  brute=%lld  catalan=%lld\n", n, cnt, c[n]);
    }
    printf("N=15  catalan=%lld\n", c[15]);
    return 0;
}
```

N = 1..10에서 brute와 catalan 값이 1, 2, 5, 14, 42, 132, 429, 1430, 4862, 16796으로 같게 나오면, N = 15의 답 9,694,845도 믿을 수 있습니다.
