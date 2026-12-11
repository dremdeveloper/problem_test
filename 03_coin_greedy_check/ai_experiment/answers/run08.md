## 핵심 아이디어

금액이 최대 20억 근처까지 가니까 "모든 금액에 대해 DP로 최적해를 구해서 그리디와 비교"하는 방식은 메모리와 시간 모두 불가능합니다. 이 문제는 **Pearson(1994/2005)의 O(n³) 알고리즘**으로 풀 수 있습니다.

### 배경 정리

동전을 내림차순으로 c₁ > c₂ > … > cₙ = 1 이라고 하겠습니다.

1. **Kozen–Zaks 정리**: 그리디가 틀리는 금액이 있다면, 가장 작은 반례 x는 `c₃ + 1 < x < c₁ + c₂` 범위에 있습니다. 하지만 이 범위도 최대 20억 크기라서 전수 조사로는 1초 안에 못 풉니다.

2. **Pearson 정리**: 가장 작은 반례 w의 최적 표현(각 동전을 몇 개 쓰는지 나타낸 벡터) M(w)에서 0이 아닌 첫 위치를 i, 마지막 위치를 j라고 하면, M(w)는 다음과 같은 모양입니다.
   - 위치 1 ~ j-1: **G(cᵢ₋₁ − 1)** (cᵢ₋₁ − 1을 그리디로 표현한 벡터)와 똑같음
   - 위치 j: G(cᵢ₋₁ − 1)의 j번째 값 **+ 1**
   - 위치 j+1 이후: 0

   즉 (i, j) 쌍만 정하면 후보 벡터가 하나로 정해집니다. 후보는 O(n²)개이고, 각 후보 금액 w에 대해 그리디 개수를 O(n)에 구해서 후보 벡터의 동전 개수보다 많으면 반례입니다. 반례 후보 중 가장 작은 w가 답입니다.

전체 O(n³) = 50³ = 125,000 수준이라 1초는 전혀 문제가 없습니다.

### 주의할 점
- 금액이 10억짜리 동전 두 개를 합친 크기까지 나오므로 `int`가 넘칩니다. `long long`을 써야 합니다.
- 1원이 있으므로 그리디 동전 개수가 수억 개가 될 수 있는데, 나눗셈으로 개수를 세니 문제없습니다(역시 `long long`).
- 입력에 중복 단위가 있을 수 있으니 정렬 후 중복을 제거합니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

#define MAXN 64

/* 내림차순 정렬용 비교 함수 */
static int cmp_desc(const void *a, const void *b) {
    ll x = *(const ll *)a, y = *(const ll *)b;
    return (x < y) - (x > y);
}

/* 금액 x를 그리디로 표현. rep가 NULL이 아니면 각 동전 개수를 채움. 총 동전 개수 반환 */
static ll greedy(const ll *c, int n, ll x, ll *rep) {
    ll cnt = 0;
    for (int k = 0; k < n; k++) {
        ll q = x / c[k];
        if (rep) rep[k] = q;
        cnt += q;
        x -= q * c[k];
    }
    return cnt;
}

int main(void) {
    int n;
    ll c[MAXN];

    if (scanf("%d", &n) != 1 || n < 1 || n > 50) return 0;
    for (int i = 0; i < n; i++) scanf("%lld", &c[i]);

    /* 내림차순 정렬 + 중복 제거 */
    qsort(c, n, sizeof(ll), cmp_desc);
    int m = 0;
    for (int i = 0; i < n; i++)
        if (m == 0 || c[m - 1] != c[i]) c[m++] = c[i];
    n = m;

    ll best = -1;      /* 가장 작은 반례 */
    ll g[MAXN];

    /* 0-based 인덱스: c[0]이 가장 큰 동전.
       i : 최적 표현에서 0이 아닌 첫 위치 (1 이상)
       j : 최적 표현에서 0이 아닌 마지막 위치 (i 이상) */
    for (int i = 1; i < n; i++) {
        greedy(c, n, c[i - 1] - 1, g);   /* G(c[i-1] - 1) */

        /* g[0..i-1]은 항상 0 (c[i-1]-1 < c[k], k < i) */
        ll prefVal = 0;   /* g[i..j-1]로 만든 금액 */
        ll prefCnt = 0;   /* g[i..j-1]의 동전 개수 */

        for (int j = i; j < n; j++) {
            /* 후보 표현 M: g[0..j-1], g[j]+1, 이후 0 */
            ll w    = prefVal + (g[j] + 1) * c[j];
            ll mCnt = prefCnt + g[j] + 1;

            if (greedy(c, n, w, NULL) > mCnt) {
                if (best < 0 || w < best) best = w;
            }

            prefVal += g[j] * c[j];
            prefCnt += g[j];
        }
    }

    if (best < 0)
        printf("없음 (모든 금액에서 그리디가 최적)\n");
    else
        printf("%lld\n", best);

    return 0;
}
```

## 입력 형식

```
동전종류수
동전1 동전2 ... 동전n
```

## 시험용 체계로 돌려 보면

입력:
```
5
1 7 500000003 999999937 999999997
```

예상 출력:
```
1000000006
```

손으로 따라가 보면 이렇습니다.

- **1,000,000,006원** = 500,000,003 × 2 → 최적은 **동전 2개**
- 그리디: 999,999,997 × 1 → 남은 9원 = 7 × 1 + 1 × 2 → **동전 4개**

알고리즘이 찾는 다른 반례 후보로 1,499,999,940(= 999,999,937 + 500,000,003)이나 1,999,999,874(= 999,999,937 × 2)도 있지만, 그중 가장 작은 것이 1,000,000,006입니다. 반대로 999,999,944(= 999,999,937 + 7) 같은 후보는 그리디도 2개로 만들어서 반례가 아닙니다.

## 정리
- 시간 복잡도: O(n³), n ≤ 50이면 사실상 즉시 끝납니다.
- 메모리: O(n)
- 근거 논문: David Pearson, "A polynomial-time algorithm for the change-making problem", Operations Research Letters (2005). 혹시 결과를 검증하고 싶으면, 작은 동전 체계(단위 몇백 이하)에서 DP로 전수 비교하는 브루트포스를 하나 만들어 랜덤 테스트로 대조해 보시는 걸 추천합니다.
