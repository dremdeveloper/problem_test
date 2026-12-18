/* 그리디 동전 체계의 최소 반례 찾기 (Pearson의 O(n^3) 판별법)
 * 입력: 줄마다 n c1 c2 ... cn (큰 단위부터, cn = 1), 파일 끝까지
 * 출력: 줄마다 최소 반례 금액, 없으면 0 */
#include <stdio.h>

static long long c[64];
static int n;

/* 금액 x를 그리디로 거슬러 줄 때의 동전 개수 */
static long long greedy_count(long long x) {
    long long cnt = 0;
    for (int k = 0; k < n && x > 0; k++) {
        cnt += x / c[k];
        x %= c[k];
    }
    return cnt;
}

static long long first_counterexample(void) {
    long long best = 0;
    for (int i = 1; i < n; i++) {
        /* c[i-1]-1을 그리디로 거슬러 주면서 j번째 동전까지의 앞부분을 쌓는다 */
        long long rem = c[i - 1] - 1;
        long long sum = 0, cnt = 0;
        for (int j = i; j < n; j++) {
            long long q = rem / c[j];
            rem %= c[j];
            sum += q * c[j];
            cnt += q;
            long long w = sum + c[j];   /* 앞부분에 c[j]를 하나 더한 후보 */
            if ((best == 0 || w < best) && greedy_count(w) > cnt + 1)
                best = w;
        }
    }
    return best;
}

int main(void) {
    while (scanf("%d", &n) == 1) {
        if (n < 1 || n > 50) return 1;
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1) return 1;
        printf("%lld\n", first_counterexample());
    }
    return 0;
}
