## 접근 방법

단위가 최대 10억 원이라서 "금액별로 DP를 돌려 그리디 결과와 비교"하는 방식은 쓸 수 없습니다. Kozen–Zaks 정리에 따르면 반례가 있을 경우 가장 작은 반례는 `가장 큰 동전 + 두 번째로 큰 동전`보다 작습니다. 하지만 이 범위도 최대 약 20억이라서 1초 안에 DP로 훑을 수는 없습니다.

그래서 **Pearson(1994)의 O(n³) 알고리즘**을 씁니다. 핵심 아이디어는 다음과 같습니다.

동전을 내림차순으로 `c[0] > c[1] > ... > c[n-1] = 1`이라고 하고, 금액 x의 그리디 표현(동전별 개수 벡터)을 `G(x)`라고 하겠습니다. Pearson은 **가장 작은 반례 w의 최적 표현은 반드시 아래 형태 중 하나**라는 것을 증명했습니다.

1. 어떤 i(1 ≤ i < n)를 골라 `G(c[i-1] - 1)`을 구합니다.
2. 어떤 j(i ≤ j < n)를 골라, 이 벡터에서 인덱스 0..j-1은 그대로 두고, j번째 값에 1을 더하고, j+1 이후는 0으로 만듭니다.
3. 이렇게 만든 벡터 M이 나타내는 금액 w에 대해, 그리디로 낸 동전 수가 M의 동전 수보다 많으면 w는 반례입니다.

후보는 (i, j) 쌍이라 O(n²)개이고, 각 후보마다 그리디 계산이 O(n)이므로 전체가 O(n³)입니다. n = 50이면 연산이 십만 번 남짓이라 1초 제한과는 거리가 멉니다. 후보 중 반례인 것들의 최솟값이 곧 전체에서 가장 작은 반례입니다. 반례 후보가 하나도 없으면 그 동전 체계에서는 그리디가 항상 최적입니다.

값의 범위는 후보 금액이 `(c[i-1] - 1) + c[j]` 미만이라 20억을 넘지 않습니다. int로는 넘칠 수 있으니 `long long`을 씁니다.

## C 코드

입력 형식은 첫 줄에 동전 종류 수 n, 다음 줄에 동전 단위 n개라고 가정했습니다(순서 상관없음, 중복 허용).

```c
#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

#define MAXN 55

static int n;
static ll c[MAXN];   /* 내림차순으로 정렬된 동전 단위 */

static int cmp_desc(const void *a, const void *b) {
    ll x = *(const ll *)a, y = *(const ll *)b;
    return (x < y) - (x > y);
}

/* x원을 그리디로 냈을 때의 동전 개수를 반환.
   g가 NULL이 아니면 동전별 사용 개수를 g[]에 기록한다. */
static ll greedy(ll x, ll *g) {
    ll cnt = 0;
    for (int k = 0; k < n; k++) {
        ll q = x / c[k];
        if (g) g[k] = q;
        cnt += q;
        x -= q * c[k];
    }
    return cnt;
}

int main(void) {
    if (scanf("%d", &n) != 1) return 0;
    for (int i = 0; i < n; i++) scanf("%lld", &c[i]);

    /* 내림차순 정렬 + 중복 제거 */
    qsort(c, n, sizeof(ll), cmp_desc);
    int m = 0;
    for (int i = 0; i < n; i++)
        if (m == 0 || c[m - 1] != c[i]) c[m++] = c[i];
    n = m;

    if (c[n - 1] != 1) {
        printf("1원 동전이 없습니다.\n");
        return 0;
    }

    ll best = -1;
    ll g[MAXN];

    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1 의 그리디 표현. c[0..i-1]은 이 값보다 크므로 g[0..i-1] = 0 */
        greedy(c[i - 1] - 1, g);

        ll prefix_val = 0;   /* g[i..j-1]이 나타내는 금액 */
        ll prefix_cnt = 0;   /* g[i..j-1]의 동전 개수 */

        for (int j = i; j < n; j++) {
            /* 후보 M: 0..j-1은 g 그대로, j번째는 g[j] + 1, 나머지는 0 */
            ll w   = prefix_val + (g[j] + 1) * c[j];
            ll cnt = prefix_cnt + g[j] + 1;

            if (greedy(w, NULL) > cnt) {          /* 그리디가 더 많이 씀 -> 반례 */
                if (best < 0 || w < best) best = w;
            }

            prefix_val += g[j] * c[j];
            prefix_cnt += g[j];
        }
    }

    if (best < 0)
        printf("없음\n");
    else
        printf("%lld\n", best);

    return 0;
}
```

## 시험용 체계로 확인

입력:

```
5
1 7 500000003 999999937 999999997
```

손으로 후보를 따라가 보면 다음과 같습니다(내림차순 c = 999999997, 999999937, 500000003, 7, 1).

- i = 1: `G(999999996)` = (0, 1, 0, 8, 3)
  - j = 1 → w = 2 × 999999937 = 1,999,999,874 (반례)
  - j = 2 → w = 999999937 + 500000003 = 1,499,999,940 (반례)
  - j = 3 → w = 1,000,000,000 (그리디 4개로 더 적음, 반례 아님)
  - j = 4 → w = 999,999,997 (그리디 1개, 반례 아님)
- i = 2: `G(999999936)` = (0, 0, 1, 71428561, 6)
  - j = 2 → w = 2 × 500000003 = **1,000,000,006** (반례)
  - j = 3, 4 → w = 999,999,937 (그리디 1개, 반례 아님)
- i = 3, 4: 반례 없음

따라서 출력은 다음과 같습니다.

```
1000000006
```

1,000,000,006원을 그리디로 내면 999,999,997 + 7 + 1 + 1로 4개가 필요하지만, 500,000,003 × 2로 내면 2개면 됩니다. 이보다 작은 금액에서는 그리디가 항상 최적이라, 이 체계에서 그리디가 틀리는 가장 작은 금액은 1,000,000,006원입니다.

## 참고

- Pearson, D. "A Polynomial-time Algorithm for the Change-Making Problem", Operations Research Letters, 2005(기술 보고서는 1994).
- Kozen, D. and Zaks, S. "Optimal Bounds for the Change-Making Problem", 1994. 반례 범위의 상한 `c1 + c2`가 이 논문에서 나옵니다.
