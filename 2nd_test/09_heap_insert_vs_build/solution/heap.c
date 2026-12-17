/* 문제 09 2차 풀이: 같은 배열의 복사본으로 순차 삽입과 상향식 구축을 잽니다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static long long c, up;

static void sw(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void ins(int *H, int i) {
    while (i > 1) {
        c++;
        if (H[i] <= H[i / 2])
            break;
        sw(&H[i], &H[i / 2]);
        i /= 2;
        up++;
    }
}

static void down(int *H, int i, int n) {
    for (;;) {
        int l = 2 * i, m;
        if (l > n)
            return;
        m = l;
        if (l + 1 <= n) {
            c++;
            if (H[l + 1] > H[l])
                m = l + 1;
        }
        c++;
        if (H[m] <= H[i])
            return;
        sw(&H[i], &H[m]);
        i = m;
    }
}

static int okh(const int *H, int n, char *s) {
    memset(s, 0, (size_t)n + 1);
    for (int i = 1; i <= n; i++) {
        if (i > 1 && H[i] > H[i / 2])
            return 0;
        if (s[H[i]]++)
            return 0;
    }
    return 1;
}

int main(void) {
    int bad = 0;
    char *s = malloc(1000001);
    int *a = malloc(4000004), *b = malloc(4000004);
    for (int n = 10000; n <= 1000000; n *= 10) {
        double si = 0, sb = 0, su = 0, l1 = 99, h1 = 0, l2 = 99, h2 = 0;
        for (int seed = 1; seed <= 5; seed++) {
            unsigned long long x = (unsigned long long)seed * 0x9E3779B97F4A7C15ULL;
            for (int i = 1; i <= n; i++)
                a[i] = i;
            for (int i = n; i > 1; i--) {
                x ^= x << 13;
                x ^= x >> 7;
                x ^= x << 17;
                sw(&a[i], &a[1 + (x >> 11) % (unsigned)i]);
            }
            memcpy(b, a, 4u * (size_t)(n + 1));
            c = up = 0;
            for (int i = 1; i <= n; i++)
                ins(a, i);
            double r = (double)c / n;
            si += r;
            su += (double)up / n;
            if (r < l1)
                l1 = r;
            if (r > h1)
                h1 = r;
            bad += !okh(a, n, s);
            c = 0;
            for (int i = n / 2; i; i--)
                down(b, i, n);
            r = (double)c / n;
            sb += r;
            if (r < l2)
                l2 = r;
            if (r > h2)
                h2 = r;
            bad += !okh(b, n, s);
        }
        printf("N=%7d 무작위: 삽입 %.4f (%.4f~%.4f, 올라간 단계 %.4f) 상향식 %.4f (%.4f~%.4f)\n", n, si / 5,
               l1, h1, su / 5, sb / 5, l2, h2);
        for (int d = 0; d < 2; d++) {
            for (int i = 1; i <= n; i++)
                a[i] = b[i] = d ? n + 1 - i : i;
            c = 0;
            for (int i = 1; i <= n; i++)
                ins(a, i);
            double p = (double)c / n;
            long long ci = c;
            bad += !okh(a, n, s);
            c = 0;
            for (int i = n / 2; i; i--)
                down(b, i, n);
            bad += !okh(b, n, s);
            printf("          %s: 삽입 %.4f(총 %lld) 상향식 %.4f(총 %lld)\n", d ? "내림차순" : "오름차순", p,
                   ci, (double)c / n, c);
        }
    }
    int over = 0;
    long long worst = 0;
    for (int n = 1; n <= 5000; n++) {
        for (int i = 1; i <= n; i++)
            b[i] = i;
        c = 0;
        for (int i = n / 2; i; i--)
            down(b, i, n);
        if (c > 2LL * (n - 1))
            over++;
        if (2LL * n - c < worst || n == 1)
            worst = 2LL * n - c;
    }
    printf("힙 성질·원소 보존 실패 %d, N=1~5000 오름차순 상향식이 2(N-1)을 넘은 N %d개\n", bad, over);
}
