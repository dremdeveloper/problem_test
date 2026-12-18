#include <stdio.h>
#include <stdlib.h>

#define MAXN 20

typedef unsigned long long u64;

static int n;
static int parent_[MAXN], left_[MAXN], right_[MAXN];

/* 높이 h의 최소 노드 트리(왼쪽이 1 더 높은 모양)를 만든다.
   전위 순서로 번호를 붙이므로 자식 번호는 항상 부모보다 크다. */
static int build(int h, int par)
{
    int v;

    if (h <= 0)
        return -1;
    v = n++;
    parent_[v] = par;
    left_[v] = build(h - 1, v);
    right_[v] = build(h - 2, v);
    return v;
}

/* mask에 든 노드만 있는 트리가 모든 노드에서 균형인지 검사한다. */
static int balanced(unsigned mask)
{
    int height[MAXN];
    int v;

    for (v = n - 1; v >= 0; v--) {
        int l, r;

        if (!(mask >> v & 1u)) {
            height[v] = 0;
            continue;
        }
        l = left_[v] >= 0 ? height[left_[v]] : 0;
        r = right_[v] >= 0 ? height[right_[v]] : 0;
        if (l - r > 1 || r - l > 1)
            return 0;
        height[v] = (l > r ? l : r) + 1;
    }
    return 1;
}

/* ways[mask]: mask의 노드를 모두 넣은 상태에 이르는 순서의 수.
   20! < 2^63 이므로 64비트를 넘지 않는다. */
static u64 count_orders(int need_balance)
{
    unsigned full = (1u << n) - 1u, mask;
    u64 *ways = calloc((size_t)full + 1, sizeof *ways);
    u64 answer;
    int v;

    if (ways == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    ways[0] = 1;
    for (mask = 0; mask < full; mask++) {
        if (ways[mask] == 0)
            continue;
        if (need_balance && !balanced(mask))
            continue; /* 이 상태가 되는 순간 회전이 일어난다. */
        for (v = 0; v < n; v++) {
            if (mask >> v & 1u)
                continue;
            if (parent_[v] >= 0 && !(mask >> parent_[v] & 1u))
                continue;
            ways[mask | 1u << v] += ways[mask];
        }
    }
    answer = ways[full]; /* 완성된 트리는 AVL 트리이므로 검사가 필요 없다. */
    free(ways);
    return answer;
}

int main(void)
{
    int h;

    for (h = 3; h <= 6; h++) {
        u64 no_rotation, parent_first;

        n = 0;
        build(h, -1);
        no_rotation = count_orders(1);
        parent_first = count_orders(0);
        printf("%d %llu %llu\n", h, no_rotation, parent_first);
    }
    return 0;
}
