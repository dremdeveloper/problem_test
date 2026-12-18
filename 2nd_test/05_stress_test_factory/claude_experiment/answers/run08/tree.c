/* 문제 05: 노드 n개짜리 이진 트리를 모든 모양이 같은 확률로 나오게 만든다.
 * 왼쪽 서브트리 크기를 k로 고를 확률은 C[k] * C[n-1-k] / C[n] (C는 카탈란 수).
 * C[35]까지는 64비트 정수로 정확히 계산되므로 n은 0~35를 지원한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define MAX_N 35

static uint64_t cat[MAX_N + 1];
static int catReady = 0;

/* 시드를 고정해 두면 같은 트리들이 같은 순서로 다시 나온다 */
static uint64_t rngState = 20250905ULL;

static uint64_t nextRandom(void) { /* splitmix64 */
    uint64_t z = (rngState += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* 0 이상 m 미만의 정수를 치우침 없이 고른다 */
static uint64_t randomBelow(uint64_t m) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % m;
    uint64_t r;
    do {
        r = nextRandom();
    } while (r >= limit);
    return r % m;
}

static void prepareCatalan(void) {
    cat[0] = 1;
    for (int n = 1; n <= MAX_N; n++) {
        cat[n] = 0;
        for (int k = 0; k < n; k++) cat[n] += cat[k] * cat[n - 1 - k];
    }
    catReady = 1;
}

static TNode *build(int n) {
    if (n == 0) return NULL;

    uint64_t r = randomBelow(cat[n]);
    int k = 0;
    while (r >= cat[k] * cat[n - 1 - k]) {
        r -= cat[k] * cat[n - 1 - k];
        k++;
    }

    TNode *node = malloc(sizeof *node);
    if (node == NULL) {
        fprintf(stderr, "random_tree: 메모리 부족\n");
        exit(1);
    }
    node->left = build(k);
    node->right = build(n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    if (n < 0 || n > MAX_N) {
        fprintf(stderr, "random_tree: n은 0~%d만 지원합니다\n", MAX_N);
        exit(1);
    }
    if (!catReady) prepareCatalan();
    return build(n);
}
