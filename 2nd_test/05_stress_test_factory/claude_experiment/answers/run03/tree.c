/* 문제 05: 노드 n개짜리 이진 트리의 모든 모양을 같은 확률로 만드는 생성기
 * 왼쪽 서브트리의 크기 k를 C(k) * C(n-1-k) / C(n)의 확률로 고른다(C는 카탈란 수).
 * 난수는 rand()에서 얻으므로 srand(시드)로 같은 트리를 다시 만들 수 있다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define MAX_NODES 36 /* C(36)까지 64비트 부호 없는 정수에 들어간다 */

static uint64_t catalan[MAX_NODES + 1];

static void init_catalan(void) {
    if (catalan[0] != 0) return;
    catalan[0] = 1;
    for (int n = 1; n <= MAX_NODES; n++) {
        uint64_t sum = 0;
        for (int k = 0; k < n; k++) sum += catalan[k] * catalan[n - 1 - k];
        catalan[n] = sum;
    }
}

/* rand()를 다섯 번 불러 64비트를 채우고, 비트를 고루 섞는다(일대일 변환). */
static uint64_t random64(void) {
    uint64_t x = 0;
    for (int i = 0; i < 5; i++) x = (x << 15) ^ (uint64_t)rand();
    x ^= x >> 30;
    x *= UINT64_C(0xbf58476d1ce4e5b9);
    x ^= x >> 27;
    x *= UINT64_C(0x94d049bb133111eb);
    x ^= x >> 31;
    return x;
}

/* 0 이상 bound 미만의 정수. 나머지 연산의 치우침은 다시 뽑아 없앤다. */
static uint64_t random_below(uint64_t bound) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t r;
    do {
        r = random64();
    } while (r >= limit);
    return r % bound;
}

static TNode *build(int n) {
    if (n == 0) return NULL;
    uint64_t r = random_below(catalan[n]);
    int k = 0;
    for (; k < n - 1; k++) {
        uint64_t ways = catalan[k] * catalan[n - 1 - k];
        if (r < ways) break;
        r -= ways;
    }
    TNode *node = malloc(sizeof *node);
    if (node == NULL) {
        fprintf(stderr, "random_tree: 메모리가 모자랍니다\n");
        exit(EXIT_FAILURE);
    }
    node->left = build(k);
    node->right = build(n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (n > MAX_NODES) {
        fprintf(stderr, "random_tree: 노드는 %d개까지 만들 수 있습니다\n", MAX_NODES);
        exit(EXIT_FAILURE);
    }
    init_catalan();
    return build(n);
}
