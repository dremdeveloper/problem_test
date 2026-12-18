#include <stdio.h>
#include <string.h>

/* 높이 h의 최소 노드 AVL 트리(왼쪽이 항상 한 단계 높은 모양)를 만드는 삽입 순서 세기.
 * 상태 = 지금까지 넣은 노드의 집합(비트마스크), 값 = 그 집합에 이르는 순서의 수.
 * 노드 번호는 전위 순회 순서라 자식의 번호가 부모보다 크다. */

#define MAXN 20

static int n;
static int lc[MAXN], rc[MAXN], par[MAXN];
static unsigned long long dp[1u << MAXN];

static int build(int h, int parent)
{
    int v;

    if (h <= 0)
        return -1;
    v = n++;
    par[v] = parent;
    lc[v] = build(h - 1, v);
    rc[v] = build(h - 2, v);
    return v;
}

/* 집합 mask만 넣은 트리의 모든 노드가 균형인가 */
static int balanced(unsigned mask)
{
    int height[MAXN];

    for (int v = n - 1; v >= 0; v--) {
        int a, b;
        if (!(mask >> v & 1u)) {
            height[v] = 0;
            continue;
        }
        a = lc[v] >= 0 ? height[lc[v]] : 0;
        b = rc[v] >= 0 ? height[rc[v]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        height[v] = (a > b ? a : b) + 1;
    }
    return 1;
}

static unsigned long long count_orders(int need_balance)
{
    unsigned full = (1u << n) - 1;

    memset(dp, 0, sizeof(dp[0]) * ((size_t)full + 1));
    dp[0] = 1;
    for (unsigned mask = 0; mask < full; mask++) {
        if (dp[mask] == 0)
            continue;
        for (int v = 0; v < n; v++) {
            unsigned next = mask | 1u << v;
            if (next == mask)
                continue;
            if (par[v] >= 0 && !(mask >> par[v] & 1u))
                continue;
            if (need_balance && !balanced(next))
                continue;
            dp[next] += dp[mask];
        }
    }
    return dp[full];
}

int main(void)
{
    for (int h = 3; h <= 6; h++) {
        unsigned long long no_rotation, parent_first;

        n = 0;
        build(h, -1);
        no_rotation = count_orders(1);
        parent_first = count_orders(0);
        printf("%d %llu %llu\n", h, no_rotation, parent_first);
    }
    return 0;
}
