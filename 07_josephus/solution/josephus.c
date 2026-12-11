/*
 * 문제 07: 요세푸스 문제의 생존자
 *
 *  - survivor_linear( ): N명일 때의 답을 N-1명일 때의 답으로 구하는 O(N) 점화식
 *  - survivor_fast( ): 한 바퀴를 도는 동안 제외되는 floor(N/K)명을 한꺼번에 처리하는 점화식
 *    번호는 0부터 셉니다. 반복 횟수는 O(K log N)입니다.
 *
 * 한 바퀴 처리: N명 중 K, 2K, ... 번째(0부터 세면 K-1, 2K-1, ...) 사람 c = N/K명이 빠지고,
 * 다음 차례는 마지막으로 빠진 사람 다음인 c*K번 자리에서 시작합니다.
 * 남은 N - c명 문제의 답 r(새 번호)을 원래 번호로 되돌리면
 *   r < N mod K 이면 원래 번호 = r + c*K            (바퀴 끝에 남은 사람들)
 *   그렇지 않으면 r -= N mod K 후 원래 번호 = r + r / (K-1)   (사이사이에 빠진 사람을 건너뜀)
 */
#include <stdio.h>
#include <time.h>

typedef long long ll;

static ll survivor_linear(ll n, ll k) {   /* 1부터 센 번호 */
    ll r = 0;
    for (ll i = 2; i <= n; i++) r = (r + k) % i;
    return r + 1;
}

static ll survivor_fast0(ll n, ll k) {    /* 0부터 센 번호 */
    if (n == 1) return 0;
    if (k == 1) return n - 1;
    if (k > n) return (survivor_fast0(n - 1, k) + k) % n;
    ll c = n / k;
    ll r = survivor_fast0(n - c, k);
    r -= n % k;
    if (r < 0) r += n;
    else r += r / (k - 1);
    return r;
}
static ll survivor_fast(ll n, ll k) { return survivor_fast0(n, k) + 1; }

int main(void) {
    printf("K = 2, N = 1..32:");
    int formula_ok = 1;
    for (ll n = 1; n <= 32; n++) {
        ll s = survivor_linear(n, 2);
        printf(" %lld", s);
        ll p = 1;
        while (p * 2 <= n) p *= 2;              /* N = 2^m + L */
        if (s != 2 * (n - p) + 1) formula_ok = 0;
    }
    printf("\n2L + 1 공식과 일치(N = 1..32): %s\n", formula_ok ? "예" : "아니요");

    int ok = 1;
    for (ll k = 2; k <= 5; k++)
        for (ll n = 1; n <= 1000; n++)
            if (survivor_fast(n, k) != survivor_linear(n, k)) ok = 0;
    printf("빠른 점화식과 O(N) 점화식 대조(K = 2..5, N = 1..1000): %s\n", ok ? "모두 일치" : "불일치 있음");

    clock_t t = clock();
    ll answer = survivor_fast(1000000000000000000LL, 3);
    printf("N = 10^18, K = 3: %lld번 (%.6f초)\n", answer, (double)(clock() - t) / CLOCKS_PER_SEC);

    /* O(N) 점화식으로 10^18을 하면 얼마나 걸리는지: 10^9번을 재서 10^9배 */
    t = clock();
    volatile ll sink = survivor_linear(1000000000LL, 3);
    double sec = (double)(clock() - t) / CLOCKS_PER_SEC;
    (void)sink;
    printf("O(N) 점화식: N = 10^9에 %.2f초 → N = 10^18은 약 %.0f년으로 예상\n",
           sec, sec * 1e9 / (365.25 * 24 * 3600));

    /* int로 계산하면: 10^18은 int에 담기지 않음 */
    int as_int = (int)1000000000000000000LL;
    printf("10^18을 int에 넣으면: %d\n", as_int);
    return 0;
}
