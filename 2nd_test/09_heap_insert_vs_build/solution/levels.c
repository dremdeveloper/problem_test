/* 문제 09 추가 활동: 새 원소가 올라간 단계 수의 분포. '절반씩 줄어드니 평균 1단계'라는 설명이 맞는지 봅니다. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int n = 1000000;
    int *a = malloc(4u * (size_t)(n + 1));
    long long d[32] = {0};
    unsigned long long x = 3;
    int R = 5;
    for (int r = 0; r < R; r++) {
        for (int i = 1; i <= n; i++)
            a[i] = i;
        for (int i = n; i > 1; i--) {
            x ^= x << 13;
            x ^= x >> 7;
            x ^= x << 17;
            int j = 1 + (int)((x >> 11) % (unsigned)i), t = a[i];
            a[i] = a[j];
            a[j] = t;
        }
        for (int i = 2; i <= n; i++) {
            int k = i, u = 0;
            while (k > 1 && a[k] > a[k / 2]) {
                int t = a[k];
                a[k] = a[k / 2];
                a[k / 2] = t;
                k /= 2;
                u++;
            }
            d[u]++;
        }
    }
    double T = (double)R * (n - 1), m = 0;
    long long left = 0;
    for (int i = 0; i < 32; i++)
        left += d[i];
    for (int i = 0; i < 10; i++) {
        printf("%d단계 %.2f%%, %d단계 이상 올라갈 확률 %.4f, 절반 규칙이면 %.4f\n", i, 100 * d[i] / T, i + 1,
               (left -= d[i]) / T, 1.0 / (2 << i));
    }
    for (int i = 0; i < 32; i++)
        m += i * d[i] / T;
    printf("평균 %.4f단계\n", m);
}
