/* 문제 05: 노드 n개짜리 이진 트리의 모든 모양을 같은 확률로 만드는 생성기
 *
 * C[n]을 노드 n개짜리 모양의 수(카탈란 수)라 할 때,
 * 왼쪽 서브트리 크기가 k일 확률을 C[k] * C[n-1-k] / C[n]으로 둔다.
 * 실수를 쓰지 않고 0 이상 C[n] 미만의 정수를 뽑아 정확히 맞춘다.
 * C[36]까지 64비트에 들어가므로 n은 36까지 지원한다.
 * 난수는 rand()에서 얻으므로 srand(시드)로 같은 트리를 다시 만들 수 있다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define MAX_N 36

static uint64_t catalan[MAX_N + 1];

static void init_catalan(void) {
    if (catalan[0] != 0) return;
    catalan[0] = 1;
    for (int n = 1; n <= MAX_N; n++) {
        uint64_t sum = 0;
        for (int k = 0; k < n; k++) sum += catalan[k] * catalan[n - 1 - k];
        catalan[n] = sum;
    }
}

static uint64_t rand64(void) {
    uint64_t x = 0;
    for (int i = 0; i < 5; i++) x = (x << 15) ^ (uint64_t)(rand() & 0x7FFF);
    /* 일대일 대응으로 비트를 섞는다(splitmix64의 마무리 단계) */
    x ^= x >> 30;
    x *= UINT64_C(0xbf58476d1ce4e5b9);
    x ^= x >> 27;
    x *= UINT64_C(0x94d049bb133111eb);
    x ^= x >> 31;
    return x;
}

/* 0 이상 bound 미만의 정수를 고르게 뽑는다. 나머지 때문에 치우치는 끝부분은 버린다 */
static uint64_t rand_below(uint64_t bound) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t x;
    do {
        x = rand64();
    } while (x >= limit);
    return x % bound;
}

static TNode *build(int n) {
    if (n == 0) return NULL;

    int k = 0;                       /* 왼쪽 서브트리 크기 */
    if (n > 1) {
        uint64_t r = rand_below(catalan[n]);
        for (;;) {
            uint64_t ways = catalan[k] * catalan[n - 1 - k];
            if (r < ways) break;
            r -= ways;
            k++;
        }
    }

    TNode *node = malloc(sizeof *node);
    if (node == NULL) {
        fprintf(stderr, "random_tree: out of memory\n");
        exit(1);
    }
    node->left = build(k);
    node->right = build(n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (n > MAX_N) {
        fprintf(stderr, "random_tree: n must be at most %d\n", MAX_N);
        exit(1);
    }
    init_catalan();
    return build(n);
}
