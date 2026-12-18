#include <stdio.h>
#include <stdlib.h>

#define MAX_NODE 20

static int left_child[MAX_NODE], right_child[MAX_NODE], parent[MAX_NODE];
static int node_count;

/* 높이 h의 최소 노드 트리(왼쪽이 더 높은 모양). 자식 번호 < 부모 번호. */
static int build(int h)
{
    int l, r, id;

    if (h <= 0)
        return -1;
    l = build(h - 1);
    r = build(h - 2);
    id = node_count++;
    left_child[id] = l;
    right_child[id] = r;
    parent[id] = -1;
    if (l >= 0)
        parent[l] = id;
    if (r >= 0)
        parent[r] = id;
    return id;
}

/* 부모가 빠지지 않은 노드 집합 mask가 모든 노드에서 균형인가 */
static int balanced(unsigned mask)
{
    int height[MAX_NODE];
    int i;

    for (i = 0; i < node_count; i++) {
        int hl, hr;

        if (!(mask >> i & 1u)) {
            height[i] = 0;
            continue;
        }
        hl = left_child[i] >= 0 ? height[left_child[i]] : 0;
        hr = right_child[i] >= 0 ? height[right_child[i]] : 0;
        if (hl - hr > 1 || hr - hl > 1)
            return 0;
        height[i] = (hl > hr ? hl : hr) + 1;
    }
    return 1;
}

int main(void)
{
    int h;

    for (h = 3; h <= 6; h++) {
        unsigned long long *no_rot, *topo;
        unsigned mask, full;
        int i;

        node_count = 0;
        build(h);
        full = (1u << node_count) - 1u;
        no_rot = calloc((size_t)full + 1, sizeof *no_rot);
        topo = calloc((size_t)full + 1, sizeof *topo);
        if (no_rot == NULL || topo == NULL) {
            fprintf(stderr, "메모리 부족\n");
            return 1;
        }
        no_rot[0] = topo[0] = 1;
        for (mask = 0; mask < full; mask++) {
            if (topo[mask] == 0)
                continue; /* 부모 없이 자식만 있는 집합 */
            if (no_rot[mask] != 0 && !balanced(mask))
                no_rot[mask] = 0; /* 이 집합이 되는 순간 회전이 일어난다 */
            for (i = 0; i < node_count; i++) {
                unsigned next;

                if (mask >> i & 1u)
                    continue;
                if (parent[i] >= 0 && !(mask >> parent[i] & 1u))
                    continue;
                next = mask | (1u << i);
                topo[next] += topo[mask];
                no_rot[next] += no_rot[mask];
            }
        }
        printf("%d %llu %llu\n", h, no_rot[full], topo[full]);
        free(no_rot);
        free(topo);
    }
    return 0;
}
