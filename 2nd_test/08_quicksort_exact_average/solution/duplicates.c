/* 문제 08 추가 활동: 서로 다른 키라는 가정을 깨면 식이 얼마나 어긋나는가. 값의 종류 M을 줄여 가며 잽니다. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static long long c;

static void sw(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void qs(int *A, int l, int r) {
    while (l < r) {
        int p = A[r], i = l - 1;
        for (int j = l; j < r; j++) {
            c++;
            if (A[j] < p)
                sw(&A[++i], &A[j]);
        }
        sw(&A[i + 1], &A[r]);
        i++;
        if (i - l < r - i) {
            qs(A, l, i - 1);
            l = i + 1;
        } else {
            qs(A, i + 1, r);
            r = i - 1;
        }
    }
}

int main(void) {
    int n = 1000000;
    double h = 0;
    for (int i = 1; i <= n; i++)
        h += 1.0 / i;
    double ex = 2 * (n + 1.0) * h - 4.0 * n;
    int *a = malloc(4u * (size_t)n);
    int M[] = {1000000, 100000, 10000, 1000, 100};
    unsigned long long s = 7;
    for (int k = 0; k < 5; k++) {
        double t = 0;
        for (int r = 0; r < 3; r++) {
            for (int i = 0; i < n; i++) {
                s ^= s << 13;
                s ^= s >> 7;
                s ^= s << 17;
                a[i] = (int)((s >> 16) % (unsigned)M[k]);
            }
            c = 0;
            qs(a, 0, n - 1);
            t += c;
        }
        t /= 3;
        printf(
            "값의 종류 %7d가지(값마다 약 %6d개): 비교 %.4g회, 식의 %.2f배, 같은 값끼리의 비교 N*g/2 = %.4g\n",
            M[k], n / M[k], t, t / ex, (double)n * n / M[k] / 2);
    }
}
