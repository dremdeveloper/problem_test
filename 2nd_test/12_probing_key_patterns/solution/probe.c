/* 문제 12 2차 풀이. 실행: ./probe          12칸 측정(표본, 미삽입 키 가중, 자리 균등)
 *                  ./probe --load     적재율별 성공 탐색과 체이닝
 *                  ./probe --gcd      최대공약수별 성공 탐색
 *                  ./probe --mix      키를 한 번 더 섞은 해시
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int u32;
typedef unsigned long long ull;
static ull st;

static u32 rnd(void) {
    st ^= st << 13;
    st ^= st >> 7;
    st ^= st << 17;
    return (u32)(st >> 16);
}

static u32 T[300000];
static char U[300000];
static int m, mix;

static u32 home(u32 k) {
    if (mix) {
        k ^= k >> 16;
        k *= 0x85ebca6bu;
        k ^= k >> 13;
        k *= 0xc2b2ae35u;
        k ^= k >> 16;
    }
    return k % (u32)m;
}

static int find(u32 k, int *p) {
    int i = (int)home(k), c = 1;
    while (U[i] && T[i] != k) {
        if (++i == m)
            i = 0;
        c++;
    }
    *p = c;
    return U[i] ? i : -1 - i;
}

static int put(u32 k) {
    int c, i = find(k, &c);
    if (i >= 0)
        return 0;
    i = -1 - i;
    U[i] = 1;
    T[i] = k;
    return 1;
}

static u32 K[300000];

static void fill(int kind, int n) {
    memset(U, 0, sizeof U);
    for (int i = 0; i < n;) {
        u32 k = kind == 0 ? rnd() : kind == 1 ? (u32)i + 1 : (u32)(i + 1) * 100;
        if (put(k))
            K[i++] = k;
    }
}

static void measure(int n, double *suc, double *samp, double *wt, double *uni) {
    ull s = 0;
    int c;
    for (int i = 0; i < n; i++) {
        find(K[i], &c);
        s += (ull)c;
    }
    *suc = (double)s / n;
    s = 0;
    for (int i = 0; i < 1000000;) {
        u32 k = rnd();
        if (find(k, &c) >= 0)
            continue;
        s += (ull)c;
        i++;
    }
    *samp = s / 1e6;
    static int len[300000], in[300000];
    memset(in, 0, sizeof in);
    for (int i = 0; i < n; i++)
        in[K[i] % (u32)m]++;
    int e = 0;
    while (U[e])
        e++;
    int d = 1;
    len[e] = 1;
    for (int t = 1; t < m; t++) {
        int i = (e - t + m) % m;
        d = U[i] ? d + 1 : 1;
        len[i] = d;
    }
    ull q = (1ULL << 32) / (ull)m, r = (1ULL << 32) % (ull)m;
    double w = 0, x = 0;
    for (int i = 0; i < m; i++) {
        w += (double)(q + ((ull)i < r) - (ull)in[i]) * len[i];
        x += len[i];
    }
    *wt = w / (4294967296.0 - n);
    *uni = x / m;
}

static int g(int a, int b) {
    return b ? g(b, a % b) : a;
}

int main(int a, char **v) {
    const char *nm[3] = {"무작위", "이어진 정수", "100의 배수"};
    int M[2] = {100000, 100003};
    if (a > 1 && !strcmp(v[1], "--load")) {
        double L[4] = {.5, .7, .9, .95};
        m = 100000;
        for (int l = 0; l < 4; l++) {
            int n = (int)(L[l] * m + .5);
            double s = 0, lo = 99, hi = 0, ch = 0;
            for (int t = 1; t <= 20; t++) {
                st = (ull)t * 0x9E3779B97F4A7C15ULL;
                fill(0, n);
                double z = 0;
                int c;
                for (int i = 0; i < n; i++) {
                    find(K[i], &c);
                    z += c;
                }
                z /= n;
                s += z;
                if (z < lo)
                    lo = z;
                if (z > hi)
                    hi = z;
                static int b[300000];
                memset(b, 0, sizeof b);
                double y = 0;
                for (int i = 0; i < n; i++)
                    y += ++b[K[i] % 100000u];
                ch += y / n;
            }
            printf("적재율 %.2f: 성공 %.3f (%.2f~%.2f), 식 %.3f, 체이닝 %.3f\n", L[l], s / 20, lo, hi,
                   .5 * (1 + 1 / (1 - L[l])), ch / 20);
        }
        return 0;
    }
    if (a > 1 && !strcmp(v[1], "--gcd")) {
        int W[] = {100003, 100002, 100004, 100005, 100010, 100020, 100025, 100050, 100000};
        for (int i = 0; i < 9; i++) {
            m = W[i];
            int n = (int)(.9 * m);
            st = 1;
            fill(2, n);
            double s, x, y, z;
            measure(n, &s, &x, &y, &z);
            int d = g(100, m);
            printf("m=%d 최대공약수 %d: 성공 %.2f, 예측 (1+0.9g)/2 = %.2f, 실패(가중) %.2f\n", m, d, s,
                   (1 + .9 * d) / 2, y);
        }
        return 0;
    }
    if (a > 1 && !strcmp(v[1], "--mix"))
        mix = 1;
    for (int j = 0; j < 2; j++)
        for (int k = 0; k < 3; k++) {
            m = M[j];
            int n = (int)((long long)m * 9 / 10);
            int R = k ? 1 : 10;
            double S[4] = {0}, Q[4] = {0};
            for (int t = 1; t <= R; t++) {
                st = (ull)t * 0x9E3779B97F4A7C15ULL;
                fill(k, n);
                double z[4];
                measure(n, z, z + 1, z + 2, z + 3);
                for (int i = 0; i < 4; i++) {
                    S[i] += z[i];
                    Q[i] += z[i] * z[i];
                }
            }
            printf("m=%d %-12s 성공 %.3f", m, nm[k], S[0] / R);
            if (!k)
                printf("±%.3f", sqrt(Q[0] / R - S[0] / R * S[0] / R));
            printf(" 실패표본 %.3f", S[1] / R);
            if (!mix) {
                printf(" 실패가중 %.3f", S[2] / R);
                if (!k)
                    printf("±%.3f", sqrt(Q[2] / R - S[2] / R * S[2] / R));
                printf(" 자리균등 %.3f", S[3] / R);
                if (k) {
                    double z = 0;
                    int c;
                    for (int i = n + 1; i <= m; i++) {
                        find((u32)i * (k == 2 ? 100u : 1u), &c);
                        z += c;
                    }
                    printf(" 다음에 들어올 키 %d개 %.3f", m - n, z / (m - n));
                }
            }
            puts("");
        }
}
