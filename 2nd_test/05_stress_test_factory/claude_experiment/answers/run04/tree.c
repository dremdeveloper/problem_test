/* 문제 05 모양이 균등한 무작위 이진 트리
 * 왼쪽 서브트리 크기 k를 C[k] * C[n-1-k] / C[n]의 확률로 고른다(C는 카탈랑 수).
 * 난수는 rand( )를 쓰므로 srand(시드)로 같은 트리를 다시 만들 수 있다. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "tree_iface.h"

#define MAX_N 35    /* C[35]까지는 64비트 정수에 넉넉히 들어간다 */

static uint64_t cat[MAX_N + 1];

static void init_catalan(void) {
    if (cat[0] != 0) return;
    cat[0] = 1;
    for (int n = 1; n <= MAX_N; n++)
        for (int k = 0; k < n; k++)
            cat[n] += cat[k] * cat[n - 1 - k];
}

/* RAND_MAX가 32767인 환경도 있으므로 15비트씩 모아 64비트를 만든다 */
static uint64_t rand64(void) {
    uint64_t r = 0;
    for (int i = 0; i < 5; i++)
        r = (r << 15) | (uint64_t)(rand() & 0x7fff);
    return r;
}

/* 0 이상 m 미만의 정수를 치우침 없이 고른다 */
static uint64_t rand_below(uint64_t m) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % m;
    uint64_t r;
    do {
        r = rand64();
    } while (r >= limit);
    return r % m;
}

static TNode *build(int n) {
    if (n == 0) return NULL;

    uint64_t r = rand_below(cat[n]);
    int k = 0;
    while (r >= cat[k] * cat[n - 1 - k]) {
        r -= cat[k] * cat[n - 1 - k];
        k++;
    }

    TNode *node = malloc(sizeof(TNode));
    if (node == NULL) {
        fprintf(stderr, "random_tree: 메모리 부족\n");
        exit(EXIT_FAILURE);
    }
    node->left = build(k);
    node->right = build(n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (n > MAX_N) {
        fprintf(stderr, "random_tree: n은 %d 이하여야 합니다\n", MAX_N);
        exit(EXIT_FAILURE);
    }
    init_catalan();
    return build(n);
}
