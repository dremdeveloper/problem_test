#include <stdio.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 20

static int lch[MAXN], rch[MAXN], par[MAXN], sz[MAXN];
static int post[MAXN], npost;
static int S[7];
static u64 ways[1u << MAXN];

/* 키 lo부터 S(h)개를 쓰는 높이 h의 최소 노드 트리. 왼쪽을 더 높게 고정한다. */
static int build(int h, int lo, int parent)
{
    int v;

    if (h == 0)
        return -1;
    v = lo + S[h - 1];
    par[v] = parent;
    lch[v] = build(h - 1, lo, v);
    rch[v] = (h >= 2) ? build(h - 2, v + 1, v) : -1;
    sz[v] = S[h];
    post[npost++] = v;
    return v;
}

/* mask에 든 노드만 있을 때 모든 노드의 두 자식 높이 차가 1 이하인가 */
static int balanced(unsigned mask)
{
    int ht[MAXN];
    int i;

    for (i = 0; i < npost; i++) {
        int v = post[i], a, b;

        if (!((mask >> v) & 1u)) {
            ht[v] = 0;
            continue;
        }
        a = lch[v] >= 0 ? ht[lch[v]] : 0;
        b = rch[v] >= 0 ? ht[rch[v]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        ht[v] = (a > b ? a : b) + 1;
    }
    return 1;
}

static u64 count_no_rotation(int n)
{
    unsigned full = (1u << n) - 1, mask;
    int v;

    memset(ways, 0, sizeof(ways[0]) * ((size_t)full + 1));
    ways[0] = 1;
    for (mask = 0; mask < full; mask++) {
        if (ways[mask] == 0)
            continue;
        if (!balanced(mask)) {      /* 회전이 일어나는 상태는 버린다 */
            ways[mask] = 0;
            continue;
        }
        for (v = 0; v < n; v++) {
            if ((mask >> v) & 1u)
                continue;
            if (par[v] >= 0 && !((mask >> par[v]) & 1u))
                continue;
            ways[mask | (1u << v)] += ways[mask];
        }
    }
    return balanced(full) ? ways[full] : 0;
}

/* 부모를 자식보다 먼저 넣는 순서의 수 = n! / (각 부분 트리 크기의 곱) */
static u64 count_parent_first(int n)
{
    u64 f = 1;
    int i;

    for (i = 2; i <= n; i++)
        f *= (u64)i;                /* 20!은 64비트에 들어간다 */
    for (i = 0; i < n; i++)
        f /= (u64)sz[i];
    return f;
}

int main(void)
{
    int h;

    S[0] = 0;
    S[1] = 1;
    for (h = 2; h <= 6; h++)
        S[h] = S[h - 1] + S[h - 2] + 1;

    for (h = 3; h <= 6; h++) {
        npost = 0;
        build(h, 0, -1);
        printf("%d %llu %llu\n", h, count_no_rotation(S[h]),
               count_parent_first(S[h]));
    }
    return 0;
}
