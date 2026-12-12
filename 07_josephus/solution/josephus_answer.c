/*
 * 문제 07 답안 프로그램: 줄마다 N과 K를 읽어 생존자 번호(1부터)를 출력합니다.
 * 한 바퀴에 빠지는 ⌊N/K⌋명을 한꺼번에 처리하는 점화식을 씁니다(josephus.c의 survivor_fast( )와 같음).
 *
 * 입력: 첫 줄에 T, 다음 T줄에 "N K" (1 <= N <= 10^18, 1 <= K <= 100)
 * 실행: ./josephus_answer < ../check/in07.txt > 내_답.txt && diff 내_답.txt ../check/ans07.txt
 */
#include <stdio.h>

typedef long long ll;

static ll survivor0(ll n, ll k)            /* 0부터 센 번호 */
{
    if (n == 1) return 0;
    if (k == 1) return n - 1;
    if (k > n) return (survivor0(n - 1, k) + k) % n;
    ll c = n / k;
    ll r = survivor0(n - c, k);
    r -= n % k;
    if (r < 0) r += n;
    else r += r / (k - 1);
    return r;
}

int main(void)
{
    int T;
    if (scanf("%d", &T) != 1) return 1;
    while (T--) {
        ll n, k;
        if (scanf("%lld %lld", &n, &k) != 2 || n < 1 || k < 1 || k > 100) return 1;
        printf("%lld\n", survivor0(n, k) + 1);
    }
    return 0;
}
