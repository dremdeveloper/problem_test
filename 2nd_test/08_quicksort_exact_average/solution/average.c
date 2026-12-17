/* 문제 08 2차 풀이: 전수 평균, 점화식, 닫힌식을 기약분수로 대조하고 N = 100만에서 비율을 잽니다. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
typedef long long ll;
typedef __int128 L;
static ll cnt;

static void sw(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void qs(int *A, int l, int r) {
    if (l >= r)
        return;
    int p = A[r], i = l - 1;
    for (int j = l; j < r; j++) {
        cnt++;
        if (A[j] < p)
            sw(&A[++i], &A[j]);
    }
    sw(&A[i + 1], &A[r]);
    qs(A, l, i);
    qs(A, i + 2, r);
}

static ll g(ll a, ll b) {
    return b ? g(b, a % b) : a;
}

typedef struct {
    ll n, d;
} Q;

static Q mk(ll n, ll d) {
    ll k = g(n < 0 ? -n : n, d);
    if (!k)
        k = 1;
    Q q = {n / k, d / k};
    return q;
}

static Q add(Q a, Q b) {
    return mk(a.n * b.d + b.n * a.d, a.d * b.d);
}

static Q mul(Q a, Q b) {
    return mk(a.n * b.n, a.d * b.d);
}

static ll total;
static int bad;

static void perm(int *P, int k, int n) {
    if (k == n) {
        int A[10];
        for (int i = 0; i < n; i++)
            A[i] = P[i];
        cnt = 0;
        qs(A, 0, n - 1);
        for (int i = 0; i < n; i++)
            if (A[i] != i + 1)
                bad++;
        total += cnt;
        return;
    }
    for (int i = k; i < n; i++) {
        sw(&P[k], &P[i]);
        perm(P, k + 1, n);
        sw(&P[k], &P[i]);
    }
}

typedef struct N {
    int k;
    struct N *l, *r;
} N;

int main(void) {
    Q A[10] = {{0, 1}, {0, 1}}, H = {0, 1};
    ll f = 1;
    for (int n = 1; n <= 8; n++) {
        int P[10];
        for (int i = 0; i < n; i++)
            P[i] = i + 1;
        total = 0;
        f *= n;
        perm(P, 0, n);
        Q e = mk(total, f);
        Q s = {0, 1};
        for (int j = 0; j < n; j++)
            s = add(s, A[j]);
        A[n] = n < 2 ? mk(0, 1) : add(mk(n - 1, 1), mul(mk(2, n), s));
        H = add(H, mk(1, n));
        Q c = add(mul(mk(2 * (n + 1), 1), H), mk(-4 * n, 1));
        printf("N=%d 총합 %lld / %lld = %lld/%lld, 점화식 %s, 닫힌식 %s\n", n, total, f, e.n, e.d,
               A[n].n == e.n && A[n].d == e.d ? "일치" : "다름", c.n == e.n && c.d == e.d ? "일치" : "다름");
    }
    printf("정렬이 틀린 순열 %d개\n", bad);
    int n = 1000000;
    double h = 0;
    for (int i = 1; i <= n; i++)
        h += 1.0 / i;
    double ex = 2 * (n + 1.0) * h - 4.0 * n, lg = n * log2(n);
    printf("N=100만: 닫힌식 %.0f, N log2 N으로 나누면 %.4f, 근사식 1.39 계수 %.4f\n", ex, ex / lg,
           2 * log(2));
    int *a = malloc(4u * (size_t)n);
    unsigned long long st = 1;
    double sum = 0, sq = 0, lo = 9, hi = 0;
    int T = 20;
    for (int t = 0; t < T; t++) {
        for (int i = 0; i < n; i++)
            a[i] = i;
        for (int i = n - 1; i > 0; i--) {
            st ^= st << 13;
            st ^= st >> 7;
            st ^= st << 17;
            int j = (int)((st >> 11) % (unsigned)(i + 1));
            sw(&a[i], &a[j]);
        }
        cnt = 0;
        qs(a, 0, n - 1);
        double r = cnt / lg;
        if (t < 3)
            printf("  측정 %d: %.3f\n", t + 1, r);
        sum += r;
        sq += r * r;
        if (r < lo)
            lo = r;
        if (r > hi)
            hi = r;
    }
    printf("  %d번 평균 %.4f, 표준편차 %.4f, 범위 %.3f~%.3f\n", T, sum / T, sqrt(sq / T - sum / T * sum / T),
           lo, hi);
    /* 무작위 이진 탐색 트리 평균 깊이 */
    int m = 100000;
    N *pool = malloc(sizeof(N) * (size_t)m);
    double dep = 0;
    int R = 20;
    for (int t = 0; t < R; t++) {
        for (int i = 0; i < m; i++)
            a[i] = i;
        for (int i = m - 1; i > 0; i--) {
            st ^= st << 13;
            st ^= st >> 7;
            st ^= st << 17;
            int j = (int)((st >> 11) % (unsigned)(i + 1));
            sw(&a[i], &a[j]);
        }
        N *root = 0;
        for (int i = 0; i < m; i++) {
            N *x = &pool[i];
            x->k = a[i];
            x->l = x->r = 0;
            N **p = &root;
            while (*p) {
                dep++;
                p = a[i] < (*p)->k ? &(*p)->l : &(*p)->r;
            }
            *p = x;
        }
    }
    h = 0;
    for (int i = 1; i <= m; i++)
        h += 1.0 / i;
    printf("이진 탐색 트리 N=10만 평균 깊이: 측정 %.3f, 식 %.3f\n", dep / R / m, 2 * (1 + 1.0 / m) * h - 4);
}
