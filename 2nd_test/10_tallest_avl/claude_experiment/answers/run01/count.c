#include <stdio.h>
#include <string.h>

#define MAXN 20

static int L[MAXN], R[MAXN], P[MAXN], size_[MAXN];
static int cnt;
static unsigned long long ways[1u << MAXN]; /* 최댓값도 20! 이하라 64비트에 들어간다 */

/* 높이 h의 최소 노드 트리. 왼쪽이 한 층 더 높다.
 * 전위 순서로 번호를 붙이므로 자식 번호가 부모 번호보다 항상 크다. */
static int build(int h, int parent)
{
    int id;

    if (h <= 0)
        return -1;
    id = cnt++;
    P[id] = parent;
    L[id] = build(h - 1, id);
    R[id] = build(h - 2, id);
    size_[id] = 1 + (L[id] >= 0 ? size_[L[id]] : 0) + (R[id] >= 0 ? size_[R[id]] : 0);
    return id;
}

/* mask에 든 노드만 있는 트리가 모든 노드에서 균형인가 */
static int balanced(unsigned mask, int n)
{
    int ht[MAXN];

    for (int i = n - 1; i >= 0; i--) {
        int a, b;
        if (!(mask >> i & 1u)) {
            ht[i] = 0;
            continue;
        }
        a = L[i] >= 0 ? ht[L[i]] : 0;
        b = R[i] >= 0 ? ht[R[i]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        ht[i] = 1 + (a > b ? a : b);
    }
    return 1;
}

/* check가 1이면 회전 없는 순서, 0이면 부모를 먼저 넣기만 한 순서를 센다 */
static unsigned long long count_orders(int n, int check)
{
    unsigned full = (1u << n) - 1;

    memset(ways, 0, sizeof(ways[0]) * ((size_t)full + 1));
    ways[0] = 1;
    for (unsigned mask = 0; mask < full; mask++) {
        if (ways[mask] == 0)
            continue;
        if (check && !balanced(mask, n))
            continue; /* 이 상태에서는 이미 회전이 일어났다 */
        for (int i = 0; i < n; i++) {
            if (mask >> i & 1u)
                continue;
            if (P[i] >= 0 && !(mask >> P[i] & 1u))
                continue;
            ways[mask | 1u << i] += ways[mask];
        }
    }
    return ways[full];
}

int main(void)
{
    for (int h = 3; h <= 6; h++) {
        unsigned long long a, b;
        cnt = 0;
        build(h, -1);
        a = count_orders(cnt, 1);
        b = count_orders(cnt, 0);
        printf("%d %llu %llu\n", h, a, b);
    }
    return 0;
}
