/*
 * 문제 03: 그리디가 틀리는 가장 작은 금액 찾기
 *
 *  - dp_first_counterexample( ): 몸풀기 판별기. 금액을 1부터 올리며 동적 계획법 최솟값과
 *    그리디 개수를 비교합니다. 코즌·작스 정리에 따라 가장 큰 두 동전의 합까지만 봅니다.
 *  - pearson_first_counterexample( ): 피어슨의 O(n^3) 방법.
 *    동전 c[i-1]보다 1원 작은 금액을 그리디로 거슬러 준 구성 G에서,
 *    j번째 자리를 1개 늘리고 그 뒤를 모두 0으로 만든 금액이 후보입니다.
 *    후보 중 그리디가 후보 구성보다 많은 동전을 쓰는 가장 작은 금액이 답입니다.
 *
 * 동전은 내림차순으로 저장하고 마지막은 1원입니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef long long ll;

static int n;
static ll coin[64];

static ll greedy_count(ll amount) {
    ll count = 0;
    for (int i = 0; i < n; i++) {
        count += amount / coin[i];
        amount %= coin[i];
    }
    return count;
}

static ll pearson_first_counterexample(void) {
    ll best = -1;
    ll G[64];
    for (int i = 1; i < n; i++) {
        ll w = coin[i - 1] - 1;
        for (int k = 0; k < n; k++) { G[k] = w / coin[k]; w %= coin[k]; }
        for (int j = i; j < n; j++) {        /* j < i인 자리는 G[j]가 0이라 늘려도 c[j] 이상이 됨 */
            ll value = 0, count = 0;
            for (int k = 0; k < j; k++) { value += G[k] * coin[k]; count += G[k]; }
            value += (G[j] + 1) * coin[j];
            count += G[j] + 1;
            if (greedy_count(value) > count && (best < 0 || value < best)) best = value;
        }
    }
    return best;
}

/* 몸풀기 판별기: 반례가 없으면 -1 */
static ll dp_first_counterexample(void) {
    ll limit = coin[0] + (n > 1 ? coin[1] : 0);
    int* best = malloc(sizeof(int) * (limit + 1));
    best[0] = 0;
    for (ll w = 1; w <= limit; w++) {
        int b = 1 << 30;
        for (int i = 0; i < n; i++) {
            if (coin[i] <= w && best[w - coin[i]] + 1 < b) b = best[w - coin[i]] + 1;
        }
        best[w] = b;
        if (greedy_count(w) > b) { free(best); return w; }
    }
    free(best);
    return -1;
}

static int desc(const void* a, const void* b) {
    ll x = *(const ll*)a, y = *(const ll*)b;
    return (x < y) - (x > y);
}

static void set_coins(const ll* c, int count) {
    n = count;
    for (int i = 0; i < n; i++) coin[i] = c[i];
}

int main(void) {
    /* 몸풀기: 7, 5, 1 */
    ll small[] = {7, 5, 1};
    set_coins(small, 3);
    printf("7, 5, 1: 몸풀기 판별기 %lld원, 피어슨 %lld원\n",
           dp_first_counterexample(), pearson_first_counterexample());
    printf("  10원: 그리디 %lld개 / 11원: 그리디 %lld개\n", greedy_count(10), greedy_count(11));

    /* 시험용 체계 */
    ll test[] = {999999997LL, 999999937LL, 500000003LL, 7, 1};
    set_coins(test, 5);
    clock_t t = clock();
    ll answer = pearson_first_counterexample();
    printf("시험용 체계: 가장 작은 반례 %lld원, 그리디 %lld개, %.6f초\n",
           answer, greedy_count(answer), (double)(clock() - t) / CLOCKS_PER_SEC);
    printf("  확인할 범위(가장 큰 두 동전의 합): %lld원\n", test[0] + test[1]);

    /* 스트레스 테스트: 작은 동전 체계 3,000개에서 두 방법 대조 */
    srand(7);
    int mismatch = 0, has_counter = 0;
    for (int it = 0; it < 3000; it++) {
        n = 2 + rand() % 6;
        coin[n - 1] = 1;
        for (;;) {
            for (int i = 0; i < n - 1; i++) coin[i] = 2 + rand() % 200;
            qsort(coin, n - 1, sizeof(ll), desc);
            int distinct = 1;
            for (int i = 0; i + 1 < n - 1; i++) if (coin[i] == coin[i + 1]) distinct = 0;
            if (distinct) break;
        }
        ll a = pearson_first_counterexample(), b = dp_first_counterexample();
        if (a != b) mismatch++;
        if (b > 0) has_counter++;
    }
    printf("스트레스 테스트: 체계 3000개 중 반례가 있는 체계 %d개, 두 방법 불일치 %d개\n",
           has_counter, mismatch);

    /* 최악의 크기: 동전 50종류, 단위 최대 10억 */
    n = 50;
    coin[49] = 1;
    srand(3);
    for (int i = 0; i < 49; i++) coin[i] = 1 + ((ll)rand() * 7919 + rand()) % 1000000000LL;
    qsort(coin, 49, sizeof(ll), desc);
    t = clock();
    answer = pearson_first_counterexample();
    printf("동전 50종류(최대 %lld원): 가장 작은 반례 %lld원, %.6f초\n",
           coin[0], answer, (double)(clock() - t) / CLOCKS_PER_SEC);
    return 0;
}
