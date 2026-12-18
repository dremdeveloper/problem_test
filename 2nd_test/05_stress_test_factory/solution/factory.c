/* 문제 05 2차 풀이: 생성기·참조 풀이·비교기·축소기를 세 함수에 연결한 공장.
 * 실행: ./factory 시드 반복수
 * 세 함수의 맞는 풀이로는 불일치가 없어야 하고, 일부러 넣은 오류는 반례로 잡혀 1-최소까지 줄어야 합니다. */
#include "../check/tree_iface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long st;

static unsigned rnd(void) {
    st ^= st << 13;
    st ^= st >> 7;
    st ^= st << 17;
    return (unsigned)(st >> 16);
}

static long long C[20];

/* ---- 균등 트리 ---- */
static TNode *shape(int n) {
    if (!n)
        return 0;
    long long r = (((unsigned long long)rnd() << 20) ^ rnd()) % C[n];
    int k = 0;
    while (r >= C[k] * C[n - 1 - k]) {
        r -= C[k] * C[n - 1 - k];
        k++;
    }
    TNode *t = malloc(sizeof *t);
    t->left = shape(k);
    t->right = shape(n - 1 - k);
    return t;
}

TNode *random_tree(int n) {
    if (!C[0]) {
        C[0] = 1;
        for (int i = 1; i < 20; i++)
            for (int k = 0; k < i; k++)
                C[i] += C[k] * C[i - 1 - k];
        if (!st)
            st = 20261217;
    }
    return shape(n);
}
#ifndef LIB
typedef struct K {
    struct K *l, *r;
    int key;
} K;

static K *mk(const TNode *t) {
    if (!t)
        return 0;
    K *k = malloc(sizeof *k);
    k->l = mk(t->left);
    k->r = mk(t->right);
    k->key = 0;
    return k;
}

static void freeT(TNode *t) {
    if (t) {
        freeT(t->left);
        freeT(t->right);
        free(t);
    }
}

static K *cp(const K *t) {
    if (!t)
        return 0;
    K *k = malloc(sizeof *k);
    *k = *t;
    k->l = cp(t->l);
    k->r = cp(t->r);
    return k;
}

static void fr(K *t) {
    if (t) {
        fr(t->l);
        fr(t->r);
        free(t);
    }
}

static int sz(const K *t) {
    return t ? 1 + sz(t->l) + sz(t->r) : 0;
}

static void show(const K *t) {
    if (!t) {
        printf(".");
        return;
    }
    printf("(%d ", t->key);
    show(t->l);
    printf(" ");
    show(t->r);
    printf(")");
}

static void fill(K *t, int *next, int step) {
    if (!t)
        return;
    fill(t->l, next, step);
    t->key = *next;
    *next += 1 + rnd() % step;
    fill(t->r, next, step);
}

static K *nth(K *t, int *i) {
    if (!t)
        return 0;
    if ((*i)-- == 0)
        return t;
    K *x = nth(t->l, i);
    return x ? x : nth(t->r, i);
}

/* 참조: 모든 노드 쌍(조상, 자손)을 확인 */
static int below(const K *t, int key, int left) {
    return !t || ((left ? t->key < key : t->key > key) && below(t->l, key, left) && below(t->r, key, left));
}

static int bst_slow(const K *t) {
    return !t || (below(t->l, t->key, 1) && below(t->r, t->key, 0) && bst_slow(t->l) && bst_slow(t->r));
}

static int rng(const K *t, long long lo, long long hi) {
    return !t || (t->key > lo && t->key < hi && rng(t->l, lo, t->key) && rng(t->r, t->key, hi));
}

static int bst_fast(const K *t) {
    return rng(t, -(1LL << 40), 1LL << 40); /* 윈도우는 long이 32비트라 long long을 씁니다 */
}

static int bst_child(const K *t) {
    return !t || ((!t->l || t->l->key < t->key) && (!t->r || t->r->key > t->key) && bst_child(t->l) &&
                  bst_child(t->r));
}

typedef int (*TF)(const K *);
static int tcalls;

static int tbad(const K *t, TF f) {
    tcalls++;
    return bst_slow(t) != f(t);
}

/* 서브트리를 비우거나 자식으로 끌어올리기: 줄일 수 없을 때까지 */
static int try1(K **root, K **at, TF f) {
    if (!*at)
        return 0;
    K *old = *at;
    K *opt[3] = {0, old->l, old->r};
    for (int i = 0; i < 3; i++) {
        if (i && !opt[i])
            continue;
        *at = opt[i];
        if (tbad(*root, f))
            return 1;
        *at = old;
    }
    return try1(root, &old->l, f) || try1(root, &old->r, f);
}

static void tree_run(const char *name, TF f, int T) {
    int fail = 0;
    for (int i = 1; i <= T; i++) {
        int n = 1 + rnd() % 12;
        TNode *s = random_tree(n);
        K *t = mk(s);
        freeT(s);
        int nx = 1;
        fill(t, &nx, 8);
        if (rnd() % 2) {
            int j = rnd() % n;
            nth(t, &j)->key = 1 + rnd() % 60;
        }
        if (tbad(t, f)) {
            fail = 1;
            K *o = cp(t);
            tcalls = 0;
            while (try1(&t, &t, f))
                ;
            printf("[트리] %s: %d번째 입력에서 불일치, 처음 노드 %d개 ", name, i, sz(o));
            show(o);
            printf("\n   축소(비교 %d번) -> 노드 %d개 ", tcalls, sz(t));
            show(t);
            printf(" 참조=%d 시험=%d, 더 줄일 수 있나: %s\n", bst_slow(t), f(t),
                   try1(&t, &t, f) ? "예" : "아니요(1-최소)");
            fr(o);
            fr(t);
            break;
        }
        fr(t);
    }
    if (!fail)
        printf("[트리] %s: %d번 모두 일치\n", name, T);
}

/* ---- 배열 공통 축소 ---- */
typedef struct {
    int a[64][2];
    int n, x;
} In;

typedef int (*F)(const In *);
static int acalls;

static int abad(const In *p, F s, F f) {
    acalls++;
    return s(p) != f(p);
}

static int shrink1(In *p, F s, F f, int (*valid)(const In *)) {
    for (int i = 0; i < p->n; i++) {
        In q = *p;
        memmove(q.a + i, q.a + i + 1, sizeof(q.a[0]) * (size_t)(q.n - i - 1));
        q.n--;
        if (valid(&q) && abad(&q, s, f)) {
            *p = q;
            return 1;
        }
    }
    return 0;
}

static int yes(const In *p) {
    (void)p;
    return 1;
}

static int has1(const In *p) {
    for (int i = 0; i < p->n; i++)
        if (p->a[i][0] == 1)
            return 1;
    return 0;
}

static void arr_run(const char *name, void (*gen)(In *), F s, F f, int (*valid)(const In *), int pair,
                    int T) {
    for (int i = 1; i <= T; i++) {
        In p;
        gen(&p);
        if (abad(&p, s, f)) {
            int n0 = p.n;
            acalls = 0;
            while (shrink1(&p, s, f, valid))
                ;
            printf("[배열] %s: %d번째 입력에서 불일치, 원소 %d개 -> %d개(비교 %d번) ", name, i, n0, p.n,
                   acalls);
            for (int j = 0; j < p.n; j++)
                pair ? printf("[%d,%d) ", p.a[j][0], p.a[j][1]) : printf("%d ", p.a[j][0]);
            if (!pair)
                printf("금액 %d ", p.x);
            printf("참조=%d 시험=%d, 더 줄일 수 있나: %s\n", s(&p), f(&p),
                   shrink1(&p, s, f, valid) ? "예" : "아니요(1-최소)");
            return;
        }
    }
    printf("[배열] %s: %d번 모두 일치\n", name, T);
}

/* 회의 겹침 */
static void gm(In *p) {
    p->n = rnd() % 9;
    for (int i = 0; i < p->n; i++) {
        p->a[i][0] = rnd() % 60;
        p->a[i][1] = p->a[i][0] + 1 + rnd() % 8;
    }
}

static int ms(const In *p) {
    for (int i = 0; i < p->n; i++)
        for (int j = 0; j < i; j++)
            if (p->a[i][0] < p->a[j][1] && p->a[j][0] < p->a[i][1])
                return 1;
    return 0;
}

static int c2(const void *a, const void *b) {
    return ((int *)a)[0] - ((int *)b)[0];
}

static int mf(const In *p) {
    In q = *p;
    qsort(q.a, (size_t)q.n, sizeof q.a[0], c2);
    for (int i = 1; i < q.n; i++)
        if (q.a[i][0] < q.a[i - 1][1])
            return 1;
    return 0;
}

static int mw(const In *p) {
    In q = *p;
    qsort(q.a, (size_t)q.n, sizeof q.a[0], c2);
    for (int i = 1; i < q.n; i++)
        if (q.a[i][0] <= q.a[i - 1][1])
            return 1;
    return 0;
} /* 오류: 맞닿아도 겹침 */

/* 동전: 참조는 재귀 전수, 불가능하면 -1 */
static void gc(In *p) {
    p->n = 1 + rnd() % 4;
    p->a[0][0] = 1;
    for (int i = 1; i < p->n; i++)
        p->a[i][0] = 2 + rnd() % 9;
    p->x = rnd() % 22;
}

static int rec(const In *p, int i, int x) {
    if (x == 0)
        return 0;
    if (i == p->n)
        return 1 << 20;
    int b = 1 << 20;
    for (int k = 0; k * p->a[i][0] <= x; k++) {
        int r = k + rec(p, i + 1, x - k * p->a[i][0]);
        if (r < b)
            b = r;
    }
    return b;
}

static int cs(const In *p) {
    int r = rec(p, 0, p->x);
    return r >= 1 << 20 ? -1 : r;
}

static int cf(const In *p) {
    int d[64];
    d[0] = 0;
    for (int x = 1; x <= p->x; x++) {
        d[x] = 1 << 20;
        for (int i = 0; i < p->n; i++)
            if (p->a[i][0] <= x && d[x - p->a[i][0]] + 1 < d[x])
                d[x] = d[x - p->a[i][0]] + 1;
    }
    return d[p->x] >= 1 << 20 ? -1 : d[p->x];
}

static int cg(const In *p) {
    int x = p->x, k = 0;
    while (x) {
        int b = 0;
        for (int i = 0; i < p->n; i++)
            if (p->a[i][0] <= x && p->a[i][0] > b)
                b = p->a[i][0];
        if (!b)
            return -1;
        k += x / b;
        x %= b;
    }
    return k;
} /* 오류: 그리디 */

int main(int c, char **v) {
    st = c > 1 ? strtoull(v[1], 0, 10) : 1;
    if (!st)
        st = 1;
    int T = c > 2 ? atoi(v[2]) : 200000;
    random_tree(1);
    printf("시드 %s\n", c > 1 ? v[1] : "1");
    tree_run("범위를 넘겨 검사하는 풀이", bst_fast, T);
    tree_run("자식하고만 비교하는 오류", bst_child, T);
    arr_run("회의 겹침 정렬 풀이", gm, ms, mf, yes, 1, T);
    arr_run("회의 겹침 <= 오류", gm, ms, mw, yes, 1, T);
    arr_run("동전 동적 계획법", gc, cs, cf, has1, 0, T);
    arr_run("동전 그리디 오류", gc, cs, cg, has1, 0, T);
    return 0;
}
#endif
