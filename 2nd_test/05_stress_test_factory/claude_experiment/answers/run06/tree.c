/* 노드 n개짜리 이진 트리의 모든 모양을 같은 확률로 만든다.
 * 왼쪽 서브트리 크기 k를 C[k] * C[n-1-k] / C[n]의 확률로 고른다(C는 카탈란 수).
 * C[36]까지 64비트 부호 없는 정수에 들어가므로 n <= 36만 지원한다. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "tree_iface.h"

#define MAX_TREE_N 36

#ifndef TREE_SEED
#define TREE_SEED 20240517u /* 같은 시드면 같은 트리 열이 나온다. -DTREE_SEED=...로 바꾼다 */
#endif

static uint64_t rng_state = TREE_SEED;

/* splitmix64 */
static uint64_t next_u64(void) {
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* 0 이상 bound 미만의 정수를 치우침 없이 고른다 */
static uint64_t below(uint64_t bound) {
    uint64_t threshold = (0 - bound) % bound; /* 2^64 mod bound */
    uint64_t r;
    do {
        r = next_u64();
    } while (r < threshold);
    return r % bound;
}

static uint64_t catalan[MAX_TREE_N + 1];

static void init_catalan(void) {
    if (catalan[0]) return;
    for (int n = 1; n <= MAX_TREE_N; n++) {
        uint64_t s = 0;
        for (int k = 0; k < n; k++) {
            uint64_t l = (k == 0) ? 1 : catalan[k];
            uint64_t r = (n - 1 - k == 0) ? 1 : catalan[n - 1 - k];
            s += l * r;
        }
        catalan[n] = s;
    }
    catalan[0] = 1;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (n > MAX_TREE_N) {
        fprintf(stderr, "random_tree: n은 %d 이하여야 합니다.\n", MAX_TREE_N);
        exit(1);
    }
    init_catalan();

    uint64_t r = below(catalan[n]);
    int k = 0;
    for (;;) {
        uint64_t ways = catalan[k] * catalan[n - 1 - k];
        if (r < ways) break;
        r -= ways;
        k++;
    }

    TNode *node = malloc(sizeof *node);
    if (!node) {
        fprintf(stderr, "random_tree: 메모리 부족\n");
        exit(1);
    }
    node->left = random_tree(k);
    node->right = random_tree(n - 1 - k);
    return node;
}
