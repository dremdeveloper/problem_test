/* 문제 05: 노드 n개짜리 이진 트리를 모든 모양이 같은 확률이 되도록 만든다.
 * 왼쪽 서브트리 크기가 k일 확률을 C[k] * C[n-1-k] / C[n]으로 둔다(C는 카탈랑 수).
 * 정수로만 계산하며, C[35]까지 64비트에 들어가므로 n은 0~35를 지원한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define MAX_NODES 35

static uint64_t catalan[MAX_NODES + 1];
static uint64_t rng_state;
static int ready = 0;

/* splitmix64 */
static uint64_t next_random(void) {
    uint64_t z = (rng_state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

/* 0 이상 bound 미만의 정수를 치우침 없이 고른다. */
static uint64_t random_below(uint64_t bound) {
    uint64_t threshold = (UINT64_C(0) - bound) % bound;
    uint64_t r;
    do {
        r = next_random();
    } while (r < threshold);
    return r % bound;
}

static void prepare(void) {
    catalan[0] = 1;
    for (int n = 1; n <= MAX_NODES; n++) {
        catalan[n] = 0;
        for (int k = 0; k < n; k++) catalan[n] += catalan[k] * catalan[n - 1 - k];
    }
    /* 첫 호출 전에 srand(시드)를 불렀다면 그 시드로 같은 트리들이 다시 나온다. */
    rng_state = 0;
    for (int i = 0; i < 4; i++) rng_state = (rng_state << 16) ^ (uint64_t)rand();
    ready = 1;
}

static TNode *build(int n) {
    if (n == 0) return NULL;
    uint64_t r = random_below(catalan[n]);
    int k = 0;
    while (r >= catalan[k] * catalan[n - 1 - k]) {
        r -= catalan[k] * catalan[n - 1 - k];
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
    if (!ready) prepare();
    if (n <= 0) return NULL;
    if (n > MAX_NODES) {
        fprintf(stderr, "random_tree: n은 %d 이하여야 합니다\n", MAX_NODES);
        return NULL;
    }
    return build(n);
}
