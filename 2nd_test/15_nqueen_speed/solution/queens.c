/* 문제 15 2차 풀이: 기준·대칭·대칭+스레드. 방문 수는 첫 상태와 끝 상태까지 한 번씩 셈.
 * 실행: ./queens N             해와 방문 수(기준, 대칭), 가운데 열만의 방문·해
 *       ./queens --par N 스레드   대칭+스레드
 *       ./queens --time N 반복    기준, 대칭, 스레드 1·2·4의 중앙값과 범위
 *       ./queens --mistake        가운데 열까지 2배로 센 오류가 N=1~12에서 몇 개 틀리는지 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned int u;
typedef long long ll;

typedef struct {
    ll s, v;
} R;

static void go(u all, u c, u l, u r, R *x) {
    x->v++;
    if (c == all) {
        x->s++;
        return;
    }
    u f = all & ~(c | l | r);
    while (f) {
        u b = f & -f;
        f ^= b;
        go(all, c | b, (l | b) << 1, (r | b) >> 1, x);
    }
}

static R base(int n) {
    R x = {0, 0};
    go((1u << n) - 1, 0, 0, 0, &x);
    return x;
}

static R col(int n, int i) {
    R x = {0, 0};
    u b = 1u << i;
    go((1u << n) - 1, b, b << 1, b >> 1, &x);
    return x;
}

static R sym(int n, int wrong, R *mid) {
    R x = {0, 1};
    for (int i = 0; i < n / 2; i++) {
        R y = col(n, i);
        x.s += 2 * y.s;
        x.v += y.v;
    }
    mid->s = mid->v = 0;
    if (n % 2) {
        *mid = col(n, n / 2);
        x.s += (wrong ? 2 : 1) * mid->s;
        x.v += mid->v;
    }
    return x;
}

/* 첫 두 행을 조각으로 나눔. 첫 행만 놓은 상태는 조각을 만드는 쪽에서 한 번만 셈 */
typedef struct {
    u c, l, r;
    int w;
} J;

static J job[1024];
static int nj, nx, gn;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static R tot;

static void *work(void *_) {
    (void)_;
    R sum = {0, 0};
    for (;;) {
        pthread_mutex_lock(&mu);
        int i = nx < nj ? nx++ : -1;
        pthread_mutex_unlock(&mu);
        if (i < 0)
            break;
        R x = {0, 0};
        go((1u << gn) - 1, job[i].c, job[i].l, job[i].r, &x);
        sum.s += x.s * job[i].w;
        sum.v += x.v;
    }
    pthread_mutex_lock(&mu);
    tot.s += sum.s;
    tot.v += sum.v;
    pthread_mutex_unlock(&mu);
    return 0;
}

static R par(int n, int t) {
    u all = (1u << n) - 1;
    gn = n;
    nj = nx = 0;
    tot.s = 0;
    tot.v = 1;
    for (int i = 0; i < (n + 1) / 2; i++) {
        u b = 1u << i;
        tot.v++;
        int w = (n % 2 && i == n / 2) ? 1 : 2;
        if (b == all) {
            tot.s += w;
            continue;
        }
        u f = all & ~(b | b << 1 | b >> 1);
        while (f) {
            u d = f & -f;
            f ^= d;
            J j = {b | d, ((b << 1) | d) << 1, ((b >> 1) | d) >> 1, w};
            job[nj++] = j;
        }
    }
    pthread_t h[64];
    for (int i = 0; i < t; i++)
        pthread_create(&h[i], 0, work, 0);
    for (int i = 0; i < t; i++)
        pthread_join(h[i], 0);
    return tot;
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

static int cd(const void *a, const void *b) {
    double x = *(double *)a, y = *(double *)b;
    return (x > y) - (x < y);
}

int main(int a, char **v) {
    R m;
    if (a > 3 && !strcmp(v[1], "--par")) {
        double t = now();
        R x = par(atoi(v[2]), atoi(v[3]));
        printf("N=%s 스레드 %s: 해 %lld, 방문 %lld, %.2f초\n", v[2], v[3], x.s, x.v, now() - t);
        return 0;
    }
    if (a > 1 && !strcmp(v[1], "--mistake")) {
        int k = 0;
        printf("가운데 열까지 2배로 세면 틀리는 N:");
        for (int n = 1; n <= 12; n++) {
            R x = sym(n, 1, &m);
            if (x.s != base(n).s) {
                printf(" %d(%lld, 정답 %lld)", n, x.s, base(n).s);
                k++;
            }
        }
        printf(" -> %d개\n", k);
        return 0;
    }
    if (a > 3 && !strcmp(v[1], "--time")) {
        int n = atoi(v[2]), r = atoi(v[3]);
        const char *nm[5] = {"기준", "대칭", "대칭+스레드 1", "대칭+스레드 2", "대칭+스레드 4"};
        double b0 = 0;
        for (int k = 0; k < 5; k++) {
            double t[64];
            for (int i = 0; i < r; i++) {
                double s = now();
                R x = k == 0 ? base(n) : k == 1 ? sym(n, 0, &m) : par(n, 1 << (k - 2));
                t[i] = now() - s;
                if (!x.s)
                    puts("?");
            }
            qsort(t, (size_t)r, 8, cd);
            double md = r % 2 ? t[r / 2] : (t[r / 2 - 1] + t[r / 2]) / 2;
            if (!k)
                b0 = md;
            printf("N=%d %s: 중앙값 %.3f초 (%.3f~%.3f) %.2f배\n", n, nm[k], md, t[0], t[r - 1], b0 / md);
        }
        return 0;
    }
    int n = atoi(v[1]);
    R b = base(n), s = sym(n, 0, &m), p = par(n, 2);
    printf("N=%d 해 %lld/%lld/%lld 방문 %lld -> %lld (%.2f%%) 스레드 %lld", n, b.s, s.s, p.s, b.v, s.v,
           100.0 * s.v / b.v, p.v);
    if (n % 2)
        printf(" 가운데 열: 방문 %lld 해 %lld", m.v, m.s);
    puts("");
}
