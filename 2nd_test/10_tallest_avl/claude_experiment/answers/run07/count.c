/* 높이 h의 최소 노드 AVL 트리(왼쪽이 항상 더 높은 모양)를 만드는 삽입 순서 세기
 * 상태: 지금까지 넣은 노드의 집합(비트 마스크).  20! < 2^63 이므로 64비트로 충분하다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 20

static int n;
static int parent_[MAXN], left_[MAXN], right_[MAXN];

/* 전위 순서로 번호를 붙인다. 부모의 번호는 늘 자식보다 작다. */
static int build(int h, int parent)
{
    int id;

    if (h <= 0)
        return -1;
    id = n++;
    parent_[id] = parent;
    left_[id] = build(h - 1, id);
    right_[id] = build(h - 2, id);
    return id;
}

/* 집합 mask의 노드만 있을 때 모든 노드에서 자식 높이 차가 1 이하인가 */
static int balanced(unsigned mask)
{
    int height[MAXN];
    int i;

    for (i = n - 1; i >= 0; i--) {
        int a, b;
        if (!(mask >> i & 1u)) {
            height[i] = 0;
            continue;
        }
        a = left_[i] >= 0 ? height[left_[i]] : 0;
        b = right_[i] >= 0 ? height[right_[i]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        height[i] = (a > b ? a : b) + 1;
    }
    return 1;
}

static u64 count_orders(u64 *dp, int need_balance)
{
    unsigned full = (1u << n) - 1u;
    unsigned mask;
    int i;

    memset(dp, 0, ((size_t)full + 1) * sizeof *dp);
    dp[0] = 1;
    for (mask = 0; mask < full; mask++) {
        if (dp[mask] == 0)
            continue;
        for (i = 0; i < n; i++) {
            unsigned next;
            if (mask >> i & 1u)
                continue;
            if (parent_[i] >= 0 && !(mask >> parent_[i] & 1u))
                continue;       /* 부모가 아직 없다 */
            next = mask | 1u << i;
            if (need_balance && !balanced(next))
                continue;       /* 이 삽입에서 회전이 일어난다 */
            dp[next] += dp[mask];
        }
    }
    return dp[full];
}

int main(void)
{
    u64 *dp = malloc(((size_t)1 << MAXN) * sizeof *dp);
    int h;

    if (dp == NULL) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }
    for (h = 3; h <= 6; h++) {
        u64 no_rotation, parent_first;
        n = 0;
        build(h, -1);
        no_rotation = count_orders(dp, 1);
        parent_first = count_orders(dp, 0);
        printf("%d %llu %llu\n", h, no_rotation, parent_first);
    }
    free(dp);
    return 0;
}
