## 핵심 아이디어

스택 하나로 정렬할 수 있는 순열(stack-sortable permutation)의 개수는 **카탈랑 수(Catalan number)** 와 같습니다.

왜 그런지 간단히 보면, 순열에서 가장 큰 수 N의 위치를 기준으로 생각할 수 있습니다.

- N이 들어오면 N보다 작은 수가 아직 남아 있는 한 N은 스택 바닥 쪽에 깔려 있어야 합니다.
- 그래서 N **앞에** 온 수들은 N이 들어오기 전에 모두 출력되어야 하고, N **뒤에** 온 수들은 N 위에 쌓였다가 빠져야 합니다.
- 결국 N 앞부분은 N 뒷부분의 어떤 수보다도 모두 작아야 하고, 앞부분과 뒷부분이 각각 다시 스택 정렬 가능해야 합니다.

N이 k번째 자리에 오면 앞부분 크기는 k-1, 뒷부분 크기는 N-k이므로

```
C(0) = 1
C(n) = Σ_{k=0}^{n-1} C(k) · C(n-1-k)
```

라는 카탈랑 수 점화식이 그대로 나옵니다. (같은 말로, 231 패턴을 피하는 순열의 개수이기도 합니다.)

N = 15일 때 답은 **C(15) = 9,694,845** 입니다.

참고로 15! ≈ 1.3 × 10^12 이라서 모든 순열을 직접 만들어 시뮬레이션하는 방식은 너무 느립니다. 그래서 아래 코드는 점화식(DP)으로 답을 구하고, 작은 N에 대해서는 실제 스택 시뮬레이션으로 개수를 세어 점화식이 맞는지 함께 확인하도록 했습니다.

## C 코드

```c
#include <stdio.h>

#define MAXN 15

/* ---------- 1) DP로 카탈랑 수 계산 ---------- */
long long count_by_dp(int n)
{
    long long c[MAXN + 1] = {0};
    c[0] = 1;
    for (int i = 1; i <= n; i++) {
        for (int j = 0; j < i; j++) {
            c[i] += c[j] * c[i - 1 - j];
        }
    }
    return c[n];
}

/* ---------- 2) 작은 N 검증용: 실제 스택 시뮬레이션 ---------- */

/* 순열 p[0..n-1]을 스택 하나로 정렬할 수 있으면 1, 아니면 0 */
int is_stack_sortable(const int p[], int n)
{
    int stack[MAXN];
    int top = 0;
    int next = 1;               /* 다음에 출력해야 할 수 */

    for (int i = 0; i < n; i++) {
        stack[top++] = p[i];    /* 들어온 수는 일단 스택에 넣는다 */
        /* 맨 위가 지금 출력할 차례인 수면 계속 꺼낸다 */
        while (top > 0 && stack[top - 1] == next) {
            top--;
            next++;
        }
    }
    return top == 0;            /* 스택이 비었으면 모두 순서대로 출력된 것 */
}

/* 사전순 다음 순열. 마지막 순열이면 0 반환 */
int next_permutation(int a[], int n)
{
    int i = n - 2;
    while (i >= 0 && a[i] >= a[i + 1]) i--;
    if (i < 0) return 0;

    int j = n - 1;
    while (a[j] <= a[i]) j--;
    int t = a[i]; a[i] = a[j]; a[j] = t;

    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        t = a[l]; a[l] = a[r]; a[r] = t;
    }
    return 1;
}

long long count_by_brute_force(int n)
{
    int p[MAXN];
    for (int i = 0; i < n; i++) p[i] = i + 1;

    long long cnt = 0;
    do {
        if (is_stack_sortable(p, n)) cnt++;
    } while (next_permutation(p, n));
    return cnt;
}

int main(void)
{
    /* 작은 N에서 시뮬레이션 결과와 DP 결과가 같은지 확인 */
    printf(" n | brute force |        dp\n");
    printf("---+-------------+----------\n");
    for (int n = 1; n <= 9; n++) {
        printf("%2d | %11lld | %9lld\n",
               n, count_by_brute_force(n), count_by_dp(n));
    }

    /* 본 문제: N = 15 */
    int N = 15;
    printf("\nN = %d 일 때 스택 하나로 정렬 가능한 순열의 수: %lld\n",
           N, count_by_dp(N));
    return 0;
}
```

## 예상 출력

```
 n | brute force |        dp
---+-------------+----------
 1 |           1 |         1
 2 |           2 |         2
 3 |           5 |         5
 4 |          14 |        14
 5 |          42 |        42
 6 |         132 |       132
 7 |         429 |       429
 8 |        1430 |      1430
 9 |        4862 |      4862

N = 15 일 때 스택 하나로 정렬 가능한 순열의 수: 9694845
```

## 코드 설명

- `is_stack_sortable`: 들어오는 수를 무조건 스택에 넣고, 스택 맨 위가 "지금 출력할 차례인 수"이면 바로 꺼냅니다. 이 탐욕적인 방법이 최선입니다. 꺼낼 수 있는 수를 미루면 그 위에 다른 수가 쌓여 오히려 막히기만 하기 때문입니다. 끝까지 처리했을 때 스택이 비어 있으면 정렬 가능한 순열입니다.
- `count_by_brute_force`: 모든 순열을 돌면서 위 함수로 셉니다. n! 개를 다 보므로 n = 9~10 정도까지만 현실적입니다.
- `count_by_dp`: 카탈랑 점화식으로 O(n²)에 바로 구합니다. N = 15의 답 9,694,845는 `int` 범위에도 들어가지만, N을 더 키울 때를 대비해 `long long`을 썼습니다. (`long long`으로는 C(35) 정도까지 안전합니다.)

정답만 필요하다면 `count_by_dp(15)` 한 줄로 충분하고, 결과는 **9694845** 입니다.
