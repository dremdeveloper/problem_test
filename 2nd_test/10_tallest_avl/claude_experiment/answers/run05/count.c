#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 20

static int S[7];
static int L[MAXN], R[MAXN], P[MAXN];
static int post[MAXN], npost;

/* 키 lo부터 S(h)개를 써서 왼쪽이 더 높은 최소 노드 트리를 만든다. 노드 번호 = 키 - 1 */
static int build(int lo, int h, int parent)
{
    int v;

    if (h <= 0)
        return -1;
    v = lo + S[h - 1];
    P[v] = parent;
    L[v] = build(lo, h - 1, v);
    R[v] = (h >= 2) ? build(v + 1, h - 2, v) : -1;
    post[npost++] = v;
    return v;
}

/* mask에 든 노드만으로 된 트리가 모든 노드에서 균형인가 */
static int balanced(unsigned mask)
{
    int H[MAXN] = {0};
    int i;

    for (i = 0; i < npost; i++) {
        int v = post[i], a, b;
        if (!((mask >> v) & 1u))
            continue;
        a = L[v] >= 0 ? H[L[v]] : 0;
        b = R[v] >= 0 ? H[R[v]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        H[v] = (a > b ? a : b) + 1;
    }
    return 1;
}

static u64 count(int n, int need_balance, u64 *ways)
{
    unsigned full = (1u << n) - 1u, mask;
    int v;

    memset(ways, 0, ((size_t)full + 1) * sizeof *ways);
    ways[0] = 1;
    for (mask = 0; mask < full; mask++) {
        if (ways[mask] == 0)
            continue;
        if (need_balance && !balanced(mask)) {
            ways[mask] = 0;     /* 이 집합에서는 이미 회전이 일어났다 */
            continue;
        }
        for (v = 0; v < n; v++) {
            if ((mask >> v) & 1u)
                continue;
            if (P[v] >= 0 && !((mask >> P[v]) & 1u))
                continue;
            ways[mask | (1u << v)] += ways[mask];
        }
    }
    return ways[full];          /* 완성된 트리는 균형이다 */
}

int main(void)
{
    u64 *ways;
    int h;

    S[0] = 0;
    S[1] = 1;
    for (h = 2; h <= 6; h++)
        S[h] = S[h - 1] + S[h - 2] + 1;

    ways = malloc(((size_t)1 << MAXN) * sizeof *ways);
    if (ways == NULL)
        return 1;
    for (h = 3; h <= 6; h++) {
        u64 a, b;
        npost = 0;
        build(0, h, -1);
        a = count(S[h], 1, ways);
        b = count(S[h], 0, ways);
        printf("%d %llu %llu\n", h, a, b);
    }
    free(ways);
    return 0;
}
