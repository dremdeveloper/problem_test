## 접근 방법

단위가 최대 10억 원이라서 "모든 금액을 DP로 돌려 보고 그리디와 비교하는" 방법은 쓸 수 없습니다. Kozen–Zaks 정리에 따르면 반례가 있을 경우 가장 작은 반례는 `가장 큰 동전 + 두 번째로 큰 동전`보다 작습니다. 하지만 이 범위만 해도 20억 가까이 되니 1초 안에 DP를 돌릴 수 없습니다.

그래서 **Pearson의 다항 시간 알고리즘**(Operations Research Letters, 2005)을 씁니다. 핵심 아이디어는 다음과 같습니다.

- 동전을 큰 순서로 c[0] > c[1] > ... > c[n-1] = 1 로 정렬합니다.
- 가장 작은 반례 w의 최적해(동전 개수가 가장 적은 표현)는 반드시 다음 모양입니다.
  1. 어떤 i에 대해 `c[i-1] - 1`을 그리디로 표현한 벡터 G를 구합니다.
  2. 어떤 j (j ≥ i)에 대해 G의 앞부분(0..j-1)은 그대로 두고, j번째 개수에 1을 더하고, j+1 이후는 모두 0으로 만듭니다.
- 이렇게 만든 후보 벡터 M마다 금액 w = Σ M[k]·c[k]를 계산하고, `그리디로 w를 낼 때의 동전 수 > M의 동전 수`이면 w는 반례입니다.
- 그런 w 가운데 가장 작은 값이 답이고, 하나도 없으면 그리디가 항상 최적입니다.

후보는 (i, j) 쌍으로 O(n²)개이고, 각 후보의 그리디 계산이 O(n)이라 전체 O(n³)입니다. n = 50이면 약 12만 번 연산이라 순식간에 끝납니다.

주의할 점은 후보 금액이 최대 약 20억까지 커질 수 있어서 `int`로는 넘칩니다. 그래서 `long long`을 씁니다.

## C 코드

입력 형식은 첫 줄에 동전 종류 수 n, 다음 줄에 동전 단위 n개라고 가정했습니다.

```c
#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

static int n;
static ll c[64];   /* 내림차순으로 정렬된 동전 단위 */

static int cmp_desc(const void *a, const void *b) {
    ll x = *(const ll *)a, y = *(const ll *)b;
    return (x < y) - (x > y);   /* 큰 값이 앞으로 */
}

/* x원을 그리디로 낼 때 각 동전 개수를 cnt에 채우고(NULL이면 생략), 총 개수를 반환 */
static ll greedy(ll x, ll *cnt) {
    ll total = 0;
    for (int k = 0; k < n; k++) {
        ll q = x / c[k];
        if (cnt) cnt[k] = q;
        x -= q * c[k];
        total += q;
    }
    return total;
}

int main(void) {
    if (scanf("%d", &n) != 1) return 0;
    for (int i = 0; i < n; i++) scanf("%lld", &c[i]);

    qsort(c, n, sizeof(ll), cmp_desc);

    /* 중복 단위 제거 */
    int m = 0;
    for (int i = 0; i < n; i++)
        if (m == 0 || c[m - 1] != c[i]) c[m++] = c[i];
    n = m;

    ll best = -1;   /* 가장 작은 반례, 없으면 -1 */
    ll g[64];

    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1 의 그리디 표현 */
        greedy(c[i - 1] - 1, g);

        ll prefixValue = 0;   /* sum_{k<j} g[k]*c[k] */
        ll prefixCount = 0;   /* sum_{k<j} g[k]      */
        for (int k = 0; k < i; k++) {   /* c[i-1]-1 < c[i-1] 이라 사실 모두 0 */
            prefixValue += g[k] * c[k];
            prefixCount += g[k];
        }

        for (int j = i; j < n; j++) {
            /* 후보 M: g[0..j-1] 그대로, g[j]+1, 나머지 0 */
            ll w    = prefixValue + (g[j] + 1) * c[j];
            ll size = prefixCount + (g[j] + 1);

            if (greedy(w, NULL) > size) {
                if (best == -1 || w < best) best = w;
            }

            prefixValue += g[j] * c[j];
            prefixCount += g[j];
        }
    }

    if (best == -1)
        printf("그리디가 모든 금액에서 최적입니다.\n");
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

손으로 후보를 따라가 보면 i가 `999999937`(두 번째로 큰 동전)일 때가 결정적입니다.

- `999999937 - 1 = 999999936`을 그리디로 표현하면 500,000,003원 1개 + 7원 71,428,561개 + 1원 6개입니다.
- j를 500,000,003원 자리로 잡으면 후보는 500,000,003원 2개, 금액 w = 1,000,000,006원, 동전 2개입니다.
- 같은 금액을 그리디로 내면 999,999,997원 1개 + 7원 1개 + 1원 2개, 총 4개가 됩니다.

4 > 2이므로 반례이고, 다른 후보들(1,499,999,940원, 1,999,999,874원 등)보다 작습니다. 그 아래 금액은 어느 구간이든 큰 동전 하나를 쓰고 남은 잔돈을 7원/1원으로 내는 그리디가 최적이라 반례가 없습니다.

따라서 예상 출력은 다음과 같습니다.

```
1000000006
```

답 자체가 10억을 넘기 때문에, 출력과 중간 계산 모두 `long long`으로 처리해야 한다는 점을 다시 한 번 강조드립니다.
