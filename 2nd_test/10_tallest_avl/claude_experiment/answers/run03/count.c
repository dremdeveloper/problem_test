#include <stdio.h>
#include <stdlib.h>

#define MAX_NODE 20

static int left_[MAX_NODE], right_[MAX_NODE], parent_[MAX_NODE];
static int node_count;

/* 높이 h의 최소 노드 트리를 만든다. 왼쪽이 h-1, 오른쪽이 h-2이다. */
static int build(int h, int parent)
{
    int v;

    if (h <= 0)
        return -1;
    v = node_count++;
    parent_[v] = parent;
    left_[v] = build(h - 1, v);
    right_[v] = build(h - 2, v);
    return v;
}

/* mask에 든 노드만 있을 때의 높이. 균형이 깨진 곳이 있으면 -1 */
static int height(int v, unsigned mask)
{
    int a, b;

    if (v < 0 || !(mask >> v & 1u))
        return 0;
    a = height(left_[v], mask);
    if (a < 0)
        return -1;
    b = height(right_[v], mask);
    if (b < 0 || a - b > 1 || b - a > 1)
        return -1;
    return (a > b ? a : b) + 1;
}

/* ways[S] = 노드 집합 S를 만드는 순서의 수.
   부모가 이미 들어 있는 노드만 더하고,
   need_balance가 1이면 더한 뒤에도 균형인 집합만 남긴다. */
static unsigned long long count_orders(int root, int need_balance)
{
    unsigned full = (1u << node_count) - 1u, s;
    unsigned long long *ways, answer;
    int v;

    ways = calloc((size_t)full + 1, sizeof *ways);
    if (ways == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    ways[0] = 1;
    for (s = 0; s < full; s++) {
        if (ways[s] == 0)
            continue;
        for (v = 0; v < node_count; v++) {
            unsigned t = s | (1u << v);
            if (t == s)
                continue;
            if (parent_[v] >= 0 && !(s >> parent_[v] & 1u))
                continue;
            if (need_balance && height(root, t) < 0)
                continue;
            ways[t] += ways[s];
        }
    }
    answer = ways[full];
    free(ways);
    return answer;
}

int main(void)
{
    int h;

    for (h = 3; h <= 6; h++) {
        int root;
        node_count = 0;
        root = build(h, -1);
        printf("%d %llu %llu\n", h,
               count_orders(root, 1), count_orders(root, 0));
    }
    return 0;
}
