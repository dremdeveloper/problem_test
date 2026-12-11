## 금액을 하나씩 확인하는 방법은 쓸 수 없습니다

가장 먼저 떠오르는 방법은 1원부터 금액을 하나씩 올리면서 DP로 구한 최적 개수와 그리디 개수를 비교하는 것입니다. 그런데 이 방법은 이 조건에서 통하지 않습니다.

- Kozen–Zaks 결과에 따르면 반례가 있을 경우 가장 작은 반례는 `c_max + c_second` 미만에 있습니다. 그래도 단위가 10억까지라 이 범위는 최대 약 20억입니다.
- 20억 칸짜리 DP는 메모리로도 시간으로도 1초 안에 끝낼 수 없습니다.

그래서 금액 범위와 상관없이 동전 개수 n에만 의존하는 **Pearson 알고리즘(O(n³))** 을 씁니다.

## Pearson 알고리즘의 핵심

동전을 내림차순 `c[0] > c[1] > ... > c[n-1] = 1`로 정렬합니다.

Pearson(1994)이 보인 정리는 이렇습니다. 가장 작은 반례 w가 있다면, w의 최적 표현(각 동전을 몇 개 쓰는지 나타낸 벡터)은 어떤 i ≥ 1과 j ≥ i에 대해 다음 모양을 하고 있습니다.

1. `c[i-1] - 1`원을 그리디로 표현한 벡터 G를 구합니다.
2. 인덱스 0..j-1은 G를 그대로 복사합니다.
3. 인덱스 j는 `G[j] + 1`로 둡니다.
4. 인덱스 j+1 이후는 모두 0으로 둡니다.

따라서 (i, j) 쌍마다 이렇게 만든 후보 금액 w와 그 표현의 동전 개수 |M|을 구하고, **그리디 개수(w) > |M|** 이면 w는 확실한 반례입니다(|M|개로 만들 수 있는데 그리디가 그보다 많이 썼으니까요). 정리에 따라 가장 작은 반례는 반드시 후보 안에 있으므로, 반례로 판정된 후보 중 최솟값이 곧 답입니다.

- (i, j) 쌍은 O(n²)개이고 각 후보의 그리디 계산이 O(n)이라 전체 O(n³)입니다.
- n = 50이면 대략 12만 번 연산이라 1초는 넉넉합니다.
- 후보 금액은 최대 `c[i-1] - 1 + c[j]` < 20억이라 `long long`을 쓰면 오버플로가 없습니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

/* 내림차순 정렬용 비교 함수 */
static int cmp_desc(const void *a, const void *b) {
    ll x = *(const ll *)a, y = *(const ll *)b;
    return (x < y) - (x > y);
}

/* 큰 동전부터 고르는 그리디로 w원을 만들 때 쓰는 동전 개수 */
static ll greedy_count(const ll *c, int n, ll w) {
    ll cnt = 0;
    for (int k = 0; k < n && w > 0; k++) {
        cnt += w / c[k];
        w %= c[k];
    }
    return cnt;
}

int main(void) {
    int n;
    ll c[64], g[64];

    if (scanf("%d", &n) != 1) return 0;
    for (int i = 0; i < n; i++) scanf("%lld", &c[i]);

    /* 내림차순 정렬 후 중복 제거 */
    qsort(c, n, sizeof(ll), cmp_desc);
    int m = 0;
    for (int i = 0; i < n; i++)
        if (m == 0 || c[m - 1] != c[i]) c[m++] = c[i];
    n = m;

    ll best = -1; /* 가장 작은 반례, 없으면 -1 */

    for (int i = 1; i < n; i++) {
        /* c[i-1] - 1 원의 그리디 표현 G */
        ll r = c[i - 1] - 1;
        for (int k = 0; k < n; k++) {
            g[k] = r / c[k];
            r %= c[k];
        }

        /* g[k]는 k < i에서 모두 0이므로 j = i부터 누적하면 된다 */
        ll prefix_sum = 0;   /* sum_{k<j} g[k] * c[k] */
        ll prefix_cnt = 0;   /* sum_{k<j} g[k]        */

        for (int j = i; j < n; j++) {
            ll w   = prefix_sum + (g[j] + 1) * c[j]; /* 후보 금액 */
            ll cnt = prefix_cnt + g[j] + 1;          /* 후보 표현의 동전 개수 */

            if (greedy_count(c, n, w) > cnt) {
                if (best < 0 || w < best) best = w;
            }

            prefix_sum += g[j] * c[j];
            prefix_cnt += g[j];
        }
    }

    if (best < 0)
        printf("없음 (모든 금액에서 그리디가 최적입니다)\n");
    else
        printf("%lld\n", best);

    return 0;
}
```

입력 형식은 첫 줄에 동전 종류 수 n, 다음 줄에 동전 단위 n개입니다.

```
5
1 7 500000003 999999937 999999997
```

## 시험용 체계로 손으로 따라가 보기

정렬하면 `c = [999999997, 999999937, 500000003, 7, 1]`입니다.

i = 2일 때 `c[1] - 1 = 999999936`의 그리디 표현은 500000003원 1개, 7원 71428561개, 1원 6개입니다. 여기서 j = 2로 잡으면 후보는 500000003원 2개, 즉 **w = 1,000,000,006원, |M| = 2**입니다.

그리디는 이 금액을 999,999,997 + 7 + 1 + 1, 즉 4개로 만듭니다. 4 > 2이므로 반례입니다.

다른 후보 중에는 이보다 작은 반례가 없어서(예: i = 1, j = 2의 1,499,999,940원이나 i = 1, j = 1의 1,999,999,874원도 반례지만 더 큽니다) 출력은 다음과 같을 것입니다.

```
1000000006
```

즉 이 체계에서 그리디가 처음 틀리는 금액은 1,000,000,006원이고, 최적은 500,000,003원 2개(2개), 그리디는 999,999,997원 + 7원 + 1원 + 1원(4개)입니다.

## 참고

- Pearson, D. "A Polynomial-time Algorithm for the Change-Making Problem" (Operations Research Letters, 2005; 기술 보고서는 1994).
- Kozen, D. & Zaks, S. "Optimal bounds for the change-making problem" (1994): 가장 작은 반례가 있다면 가장 큰 두 동전의 합보다 작다는 상한.
