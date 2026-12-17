/* 문제 03 2차 풀이: 피어슨 판별(O(n³))과 동적 계획법 대조.
 * 실행: ./coin < in03.txt      줄마다 최소 반례(없으면 0)
 *       ./coin --stress 개수    작은 체계를 무작위로 만들어 동적 계획법과 대조
 * 일부러 넣는 오류: -DFIRST(첫 후보를 바로 반환) -DINT32(후보 금액을 32비트로 계산)
 *                   -DNOTAIL(한 자리를 늘린 뒤 나머지를 0으로 만들지 않음) -DKZ100(큰 두 동전 합까지만 100만 칸 표) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef INT32
typedef int num;
#else
typedef long long num;
#endif
static long long first_miss(const long long *c, int n) {
    num best = 0;
    for (int i = 1; i < n; i++) {
        long long r = c[i - 1] - 1;
        num w = 0;
        num cnt = 0;
        for (int j = 0; j < n; j++) {
            long long q = r / c[j];
            r %= c[j];
            num wj = w + (num)((q + 1) * c[j]), k = cnt + (num)q + 1;
            if (j >= i) {
#ifdef NOTAIL
                num cand = wj + (num)r;
#else
                num cand = wj;
#endif
                long long x = cand, g = 0;
                for (int t = 0; t < n; t++) {
                    g += x / c[t];
                    x %= c[t];
                }
                if (k < g && (best == 0 || cand < best)) {
                    best = cand;
#ifdef FIRST
                    return best;
#endif
                }
            }
            w += (num)(q * c[j]);
            cnt += (num)q;
        }
    }
    return best;
}

static long long brute(const long long *c, int n) {
    long long lim = n > 1 ? c[0] + c[1] : 2;
    static int d[4096];
    d[0] = 0;
    for (int x = 1; x < lim; x++) {
        d[x] = 1 << 30;
        for (int i = 0; i < n; i++)
            if (c[i] <= x && d[x - c[i]] + 1 < d[x])
                d[x] = d[x - c[i]] + 1;
        int g = 0, y = x;
        for (int i = 0; i < n; i++) {
            g += y / c[i];
            y %= c[i];
        }
        if (g > d[x])
            return x;
    }
    return 0;
}

static int desc(const void *a, const void *b) {
    long long x = *(long long *)a, y = *(long long *)b;
    return (x < y) - (x > y);
}

int main(int a, char **v) {
    long long c[64];
    int n;
    if (a == 3 && !strcmp(v[1], "--stress")) {
        srand(7);
        int T = atoi(v[2]), bad = 0, ce = 0;
        for (int t = 0; t < T; t++) {
            n = 1 + rand() % 7;
            int mx = 5 + rand() % 300;
            c[0] = 1;
            int k = 1;
            while (k < n) {
                long long x = 2 + rand() % mx;
                int dup = 0;
                for (int i = 0; i < k; i++)
                    dup |= c[i] == x;
                if (!dup)
                    c[k++] = x;
                if (mx < n)
                    mx += 10;
            }
            qsort(c, n, 8, desc);
            long long p = first_miss(c, n), q = brute(c, n);
            ce += q > 0;
            if (p != q && bad++ < 3) {
                printf("불일치: ");
                for (int i = 0; i < n; i++)
                    printf("%lld ", c[i]);
                printf("-> %lld, DP %lld\n", p, q);
            }
        }
        printf("무작위 체계 %d개(반례 있음 %d개), 불일치 %d개\n", T, ce, bad);
        return bad != 0;
    }
    while (scanf("%d", &n) == 1) {
        for (int i = 0; i < n; i++)
            if (scanf("%lld", &c[i]) != 1)
                return 1;
        printf("%lld\n", first_miss(c, n));
    }
}
