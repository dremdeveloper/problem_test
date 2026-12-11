## 핵심 아이디어

단위가 최대 10억이라 "1원부터 어떤 상한까지 DP로 최적해를 구해서 그리디와 비교"하는 방식은 쓸 수 없습니다.
Kozen–Zaks 정리에 따르면 그리디가 틀리는 금액이 있다면 가장 작은 반례는 `가장 큰 두 동전의 합`보다 작지만, 이번 시험 체계에서는 그 상한이 약 20억이라 DP 배열을 만들 수 없습니다.

그래서 **Pearson(1994)의 O(n³) 알고리즘**을 씁니다. 금액 범위와 상관없이 동전 종류 수 n에만 의존하므로 n = 50이면 순식간에 끝납니다.

### Pearson 알고리즘

동전을 내림차순으로 `c[0] > c[1] > ... > c[n-1] = 1` 이라 하고, `G(x)`를 금액 x의 그리디 표현(각 동전을 몇 개 쓰는지 나타내는 벡터)이라고 합시다.

Pearson이 보인 사실은 이렇습니다. 가장 작은 반례 w가 존재하면, w의 최적 표현에서 0이 아닌 첫 위치를 i, 마지막 위치를 j라 할 때 그 최적 표현은 다음과 같은 모양입니다.

- `G(c[i-1] - 1)` 을 구한다.
- 0 ~ j-1번 칸은 그대로 두고,
- j번 칸에 1을 더하고,
- j+1번 이후 칸은 모두 0으로 만든다.

따라서 모든 (i, j) 쌍(1 ≤ i ≤ j ≤ n-1)에 대해 위 방식으로 후보 벡터 r을 만들고,

- `w = Σ r[k]·c[k]` (금액)
- `|r| = Σ r[k]` (이 표현의 동전 개수)

를 계산한 뒤, `그리디(w)의 동전 개수 > |r|` 이면 w는 반례입니다(그리디보다 적은 동전으로 w를 만드는 방법을 실제로 찾았으니까요). 이런 w 중 최솟값이 곧 가장 작은 반례이고, 하나도 없으면 그리디는 모든 금액에서 최적입니다.

- 후보 쌍: O(n²)개, 각 후보마다 금액 계산과 그리디 계산이 O(n) → 전체 O(n³)
- 후보 금액은 `c[i-1] - 1 + c[j]` 이하이므로 20억 미만이라 `long long`이면 넉넉합니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>

#define MAXN 50

/* 내림차순 정렬용 비교 함수 */
static int cmp_desc(const void *a, const void *b)
{
    long long x = *(const long long *)a;
    long long y = *(const long long *)b;
    return (x < y) - (x > y);
}

/* 금액 w를 그리디로 만들 때 쓰는 동전 개수 */
static long long greedy_count(const long long *c, int n, long long w)
{
    long long cnt = 0;
    for (int k = 0; k < n && w > 0; k++) {
        cnt += w / c[k];
        w %= c[k];
    }
    return cnt;
}

/* 금액 x의 그리디 표현을 g[]에 채운다 */
static void greedy_repr(const long long *c, int n, long long x, long long *g)
{
    for (int k = 0; k < n; k++) {
        g[k] = x / c[k];
        x %= c[k];
    }
}

int main(void)
{
    int n;
    long long c[MAXN];

    if (scanf("%d", &n) != 1 || n < 1 || n > MAXN) {
        fprintf(stderr, "동전 종류 수가 올바르지 않습니다.\n");
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%lld", &c[i]) != 1) {
            fprintf(stderr, "입력 오류\n");
            return 1;
        }
    }

    /* 내림차순 정렬 + 중복 제거 */
    qsort(c, n, sizeof(long long), cmp_desc);
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m == 0 || c[m - 1] != c[i]) c[m++] = c[i];
    }
    n = m;

    if (c[n - 1] != 1) {
        fprintf(stderr, "1원 동전이 반드시 있어야 합니다.\n");
        return 1;
    }

    long long g[MAXN];
    long long best = -1;          /* 가장 작은 반례 */
    long long best_greedy = 0;    /* 그 금액의 그리디 동전 수 */
    long long best_opt = 0;       /* 찾은 더 좋은 표현의 동전 수 */

    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1 의 그리디 표현 */
        greedy_repr(c, n, c[i - 1] - 1, g);

        for (int j = i; j < n; j++) {
            long long w = 0, cnt = 0;

            /* 0 ~ j-1 칸은 그대로 */
            for (int k = 0; k < j; k++) {
                w += g[k] * c[k];
                cnt += g[k];
            }
            /* j 칸은 1 증가, 그 뒤는 0 */
            w += (g[j] + 1) * c[j];
            cnt += g[j] + 1;

            long long gc = greedy_count(c, n, w);
            if (gc > cnt && (best < 0 || w < best)) {
                best = w;
                best_greedy = gc;
                best_opt = cnt;
            }
        }
    }

    if (best < 0) {
        printf("없음 (그리디가 모든 금액에서 최적입니다)\n");
    } else {
        printf("%lld\n", best);
        printf("그리디: %lld개, 더 적은 표현: %lld개\n", best_greedy, best_opt);
    }
    return 0;
}
```

### 입력 형식

```
5
1 7 500000003 999999937 999999997
```

첫 줄은 동전 종류 수, 둘째 줄은 동전 단위입니다(순서는 상관없음).

## 시험 체계의 결과

내림차순으로 `999,999,997 / 999,999,937 / 500,000,003 / 7 / 1` 입니다. 후보를 직접 따라가 보면 다음과 같습니다.

| i (기준 동전) | c[i-1]-1의 그리디 표현 | 반례가 되는 후보 |
|---|---|---|
| 999,999,937 | 999,999,937×1 + 7×8 + 1×3 | 1,499,999,940 / 1,999,999,874 |
| 500,000,003 | 500,000,003×1 + 7×71,428,561 + 1×6 | **1,000,000,006** |
| 7 | 7×71,428,571 + 1×5 | 없음 |
| 1 | 1×6 | 없음 |

가장 작은 반례는 **1,000,000,006원**입니다.

- 그리디: 999,999,997 + 7 + 1 + 1 → **4개**
- 최적: 500,000,003 × 2 → **2개**

그래서 프로그램 출력은 다음과 같습니다.

```
1000000006
그리디: 4개, 더 적은 표현: 2개
```

## 참고

- 시간 복잡도는 O(n³)라서 n = 50이면 약 12만 번 남짓의 연산으로 끝나 1초 제한과는 거리가 멉니다.
- 금액 범위에 비례하는 DP를 하지 않기 때문에 단위가 10억이어도 메모리 문제도 없습니다.
- 출처: D. Pearson, "A polynomial-time algorithm for the change-making problem", Operations Research Letters 33 (2005). Kozen & Zaks(1994)의 "반례는 c₁ + c₂ 미만" 정리도 함께 알아 두면 작은 단위일 때 DP 검증용으로 쓸 수 있습니다.
