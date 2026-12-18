#include <stdio.h>
#include <string.h>

#define MAXN 20

static const int S[7] = {0, 1, 2, 4, 7, 12, 20};    /* 높이별 최소 노드 수 */
static int parent_[MAXN], left_[MAXN], right_[MAXN];
static unsigned long long ways[1u << MAXN];

/* 키 lo부터 시작하는 높이 h의 최소 트리(왼쪽이 더 높은 모양)를 만듭니다. */
static int build(int lo, int h, int par)
{
    int root;

    if (h <= 0)
        return -1;
    root = lo + S[h - 1];
    parent_[root] = par;
    left_[root] = build(lo, h - 1, root);
    right_[root] = build(root + 1, h - 2, root);
    return root;
}

/* mask에 든 노드만 있을 때 v를 루트로 하는 트리의 높이. 균형이 깨졌으면 -1 */
static int height(unsigned mask, int v)
{
    int a, b;

    if (v < 0 || !(mask >> v & 1u))
        return 0;
    a = height(mask, left_[v]);
    if (a < 0)
        return -1;
    b = height(mask, right_[v]);
    if (b < 0 || a - b > 1 || b - a > 1)
        return -1;
    return (a > b ? a : b) + 1;
}

/* 상태는 지금까지 넣은 노드의 집합입니다. */
static unsigned long long count(int n, int root, int need_balance)
{
    unsigned full = (1u << n) - 1, mask;
    int v;

    memset(ways, 0, sizeof(ways[0]) * ((size_t)full + 1));
    ways[0] = 1;
    for (mask = 0; mask < full; mask++) {
        if (ways[mask] == 0)
            continue;
        for (v = 0; v < n; v++) {
            unsigned next = mask | (1u << v);

            if (next == mask)
                continue;
            if (parent_[v] >= 0 && !(mask >> parent_[v] & 1u))
                continue;
            if (need_balance && height(next, root) < 0)
                continue;
            ways[next] += ways[mask];
        }
    }
    return ways[full];
}

int main(void)
{
    int h;

    for (h = 3; h <= 6; h++) {
        int root = build(0, h, -1);
        unsigned long long no_rotation = count(S[h], root, 1);
        unsigned long long parent_first = count(S[h], root, 0);

        printf("%d %llu %llu\n", h, no_rotation, parent_first);
    }
    return 0;
}
