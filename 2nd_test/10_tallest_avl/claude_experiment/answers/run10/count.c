/* 높이 h의 최소 노드 AVL 트리(왼쪽이 더 높은 모양으로 고정)를 만드는 삽입 순서 세기
 * 출력: h  회전_없는_순서의_수  부모를_먼저_넣기만_한_순서의_수 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define MAXN 20

static int n;
static int lc[MAXN], rc[MAXN], par[MAXN], sz[MAXN];

/* 전위 순회 번호로 만든다. 자식 번호는 항상 부모 번호보다 크다. */
static int build(int h, int parent)
{
    if (h <= 0)
        return -1;
    int id = n++;
    par[id] = parent;
    int l = build(h - 1, id);
    int r = build(h - 2, id);
    lc[id] = l;
    rc[id] = r;
    sz[id] = 1 + (l >= 0 ? sz[l] : 0) + (r >= 0 ? sz[r] : 0);
    return id;
}

/* 지금까지 넣은 노드 집합이 모든 노드에서 균형인가 */
static int balanced(uint32_t mask)
{
    int ht[MAXN];
    for (int v = n - 1; v >= 0; v--) {
        if (!(mask >> v & 1u)) {
            ht[v] = 0;
            continue;
        }
        int a = lc[v] >= 0 ? ht[lc[v]] : 0;
        int b = rc[v] >= 0 ? ht[rc[v]] : 0;
        if (a - b > 1 || b - a > 1)
            return 0;
        ht[v] = 1 + (a > b ? a : b);
    }
    return 1;
}

int main(void)
{
    for (int h = 3; h <= 6; h++) {
        n = 0;
        build(h, -1);

        uint32_t full = (1u << n) - 1u;
        uint64_t *dp = calloc((size_t)full + 1, sizeof *dp);
        if (dp == NULL) {
            fprintf(stderr, "메모리 부족\n");
            return 1;
        }
        dp[0] = 1;
        for (uint32_t m = 0; m < full; m++) {
            if (dp[m] == 0 || !balanced(m))
                continue; /* 균형이 깨진 집합에서는 더 나아가지 않는다 */
            for (int v = 0; v < n; v++) {
                if (m >> v & 1u)
                    continue;
                if (par[v] >= 0 && !(m >> par[v] & 1u))
                    continue; /* 부모가 아직 없다 */
                dp[m | 1u << v] += dp[m];
            }
        }
        uint64_t no_rotation = dp[full];
        free(dp);

        /* 부모가 먼저이기만 한 순서: n! / (모든 부분 트리 크기의 곱) */
        uint64_t parent_first = 1;
        for (int i = 2; i <= n; i++)
            parent_first *= (uint64_t)i; /* 20!은 64비트에 들어간다 */
        for (int v = 0; v < n; v++)
            parent_first /= (uint64_t)sz[v];

        printf("%d %llu %llu\n", h, (unsigned long long)no_rotation,
               (unsigned long long)parent_first);
    }
    return 0;
}
