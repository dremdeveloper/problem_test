/* 문제 11 2차 풀이. 본문 규칙 그대로의 backtrack, 정확한 계산(상태별 호출 수), 커누스 추정.
 * 실행: ./subset < in11.txt            정확한 값(동적 계획법)
 *       ./subset --run N 목푯값         끝까지 돌려 세기
 *       ./subset --est N 목푯값 경로수   시드 1~10 추정
 *       ./subset --first N 목푯값       첫 선택별 하위 호출 비율
 *       ./subset --move N 목푯값        '모자람' 가지치기를 부르기 직전으로 옮겼을 때의 호출 수
 *       ./subset --queen N 경로수        N-Queen 추정 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef unsigned long long ull;
static int N, T;
static ll calls, sols;
static int moved;

static int rest(int s) {
    return (s + N) * (N - s + 1) / 2;
}

static void bt(int s, int sum) {
    calls++;
    if (sum == T) {
        sols++;
        return;
    }
    if (sum > T || s > N)
        return;
    if (sum + rest(s) < T)
        return;
    for (int x = s; x <= N; x++) {
        if (sum + x > T)
            break;
        if (moved && sum + x != T && (x == N || sum + x + rest(x + 1) < T))
            continue;
        bt(x + 1, sum + x);
    }
}

static ll CNT[130][3000];

static void dp(int s0, int sum0, ll *c, ll *z) { /* 상태마다 불린 횟수를 합이 작은 쪽부터 모음 */
    memset(CNT, 0, sizeof CNT);
    CNT[s0][sum0] = 1;
    *c = *z = 0;
    for (int sum = sum0; sum <= T; sum++)
        for (int s = 1; s <= N + 1; s++) {
            ll k = CNT[s][sum];
            if (!k)
                continue;
            *c += k;
            if (sum == T) {
                *z += k;
                continue;
            }
            if (s > N || sum + rest(s) < T)
                continue;
            for (int x = s; x <= N && sum + x <= T; x++)
                CNT[x + 1][sum + x] += k;
        }
}

static ull st;

static ull rnd(void) {
    st ^= st << 13;
    st ^= st >> 7;
    st ^= st << 17;
    return st >> 11;
}

static double path(void) {
    double e = 1, w = 1;
    int s = 1, sum = 0;
    for (;;) {
        if (sum == T || s > N || sum + rest(s) < T)
            return e;
        int hi = T - sum < N ? T - sum : N, c = hi - s + 1;
        if (c <= 0)
            return e;
        w *= c;
        e += w;
        int x = s + (int)(rnd() % (ull)c);
        sum += x;
        s = x + 1;
    }
}

static double qpath(int n) {
    double e = 1, w = 1;
    unsigned c = 0, d1 = 0, d2 = 0;
    for (int r = 0; r < n; r++) {
        int a[32], k = 0;
        for (int i = 0; i < n; i++)
            if (!(c >> i & 1) && !(d1 >> (r + i) & 1) && !(d2 >> (r - i + n) & 1))
                a[k++] = i;
        if (!k)
            break;
        w *= k;
        e += w;
        int i = a[rnd() % (ull)k];
        c |= 1u << i;
        d1 |= 1u << (r + i);
        d2 |= 1u << (r - i + n);
    }
    return e;
}

static int cd(const void *a, const void *b) {
    double x = *(double *)a, y = *(double *)b;
    return (x > y) - (x < y);
}

int main(int a, char **v) {
    if (a == 1) {
        while (scanf("%d %d", &N, &T) == 2) {
            ll c, z;
            dp(1, 0, &c, &z);
            printf("%d %d %lld %lld\n", N, T, c, z);
        }
        return 0;
    }
    if (!strcmp(v[1], "--queen")) {
        int n = atoi(v[2]), P = atoi(v[3]);
        for (int s = 1; s <= 5; s++) {
            st = (ull)s * 0x9E3779B97F4A7C15ULL;
            double t = 0;
            for (int i = 0; i < P; i++)
                t += qpath(n);
            printf("N-Queen N=%d 시드 %d: %.0f\n", n, s, t / P);
        }
        return 0;
    }
    N = atoi(v[2]);
    T = atoi(v[3]);
    ll c, z;
    if (!strcmp(v[1], "--run")) {
        bt(1, 0);
        printf("%d %d %lld %lld\n", N, T, calls, sols);
    } else if (!strcmp(v[1], "--move")) {
        bt(1, 0);
        ll a1 = calls, a2 = sols;
        calls = sols = 0;
        moved = 1;
        bt(1, 0);
        printf("N=%d 목푯값 %d: 들어간 뒤 검사 %lld번(해 %lld), 부르기 직전 검사 %lld번(해 %lld), %.1f%%\n",
               N, T, a1, a2, calls, sols, 100.0 * calls / a1);
    } else if (!strcmp(v[1], "--first")) {
        dp(1, 0, &c, &z);
        ll all = c;
        for (int x = 1; x <= 4; x++) {
            dp(x + 1, x, &c, &z);
            printf("첫 선택 %d: %.1f%%\n", x, 100.0 * c / all);
        }
    } else {
        int P = atoi(v[4]);
        dp(1, 0, &c, &z);
        double r[10], s = 0;
        for (int k = 0; k < 10; k++) {
            st = (ull)(k + 1) * 0x9E3779B97F4A7C15ULL;
            double t = 0;
            for (int i = 0; i < P; i++)
                t += path();
            r[k] = 100 * t / P / c;
            s += r[k];
        }
        qsort(r, 10, 8, cd);
        printf("경로 %d: 평균 %.2f%% 중앙값 %.2f%% 최소 %.3f%% 최대 %.3f%%\n", P, s / 10, (r[4] + r[5]) / 2,
               r[0], r[9]);
        if (P == 1000000) {
            st = 99;
            double *q = malloc(8u * (size_t)P), t = 0, big = 0;
            int nb = 0;
            for (int i = 0; i < P; i++) {
                q[i] = path();
                t += q[i];
                if (q[i] >= c) {
                    nb++;
                    big += q[i];
                }
            }
            qsort(q, P, 8, cd);
            printf("  경로 하나의 중앙값은 실제의 %.2e배, 실제 이상인 경로 %.3f%%가 합의 %.1f%%\n",
                   q[P / 2] / c, 100.0 * nb / P, 100 * big / t);
        }
    }
}
