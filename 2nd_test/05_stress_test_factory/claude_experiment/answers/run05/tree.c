/* 노드 n개짜리 이진 트리의 모든 모양을 같은 확률로 만드는 생성기
 * 왼쪽 서브트리 크기가 k일 확률을 C(k) * C(n-1-k) / C(n)으로 둡니다(C는 카탈란 수).
 * 난수는 rand()에서 얻으므로 srand(시드)로 같은 트리를 다시 만들 수 있습니다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define EXACT_MAX 35 /* C(35)까지는 uint64_t에 여유 있게 들어간다 */

static uint64_t catalan[EXACT_MAX + 1];
static int catalan_ready = 0;

static double *ratio = NULL; /* ratio[k] = C(k) / 4^k, n > EXACT_MAX일 때만 쓴다 */
static int ratio_len = 0;

static void *xmalloc(size_t size) {
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "random_tree: 메모리 부족\n");
        exit(1);
    }
    return p;
}

static uint64_t random_bits(void) {
    uint64_t x = 0;
    for (int i = 0; i < 8; i++) x = (x << 8) | (uint64_t)((rand() >> 4) & 0xFF);
    /* 비트를 섞는 일대일 함수(splitmix64의 마무리 단계) */
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x;
}

/* 0 이상 total 미만의 정수를 치우침 없이 뽑는다 */
static uint64_t random_below(uint64_t total) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % total;
    uint64_t x;
    do {
        x = random_bits();
    } while (x >= limit);
    return x % total;
}

static void prepare_catalan(void) {
    catalan[0] = 1;
    for (int n = 1; n <= EXACT_MAX; n++) {
        catalan[n] = 0;
        for (int k = 0; k < n; k++) catalan[n] += catalan[k] * catalan[n - 1 - k];
    }
    catalan_ready = 1;
}

static void prepare_ratio(int n) {
    if (n < ratio_len) return;
    free(ratio);
    ratio = xmalloc((size_t)(n + 1) * sizeof *ratio);
    ratio[0] = 1.0;
    /* C(k+1) = C(k) * 2(2k+1) / (k+2) */
    for (int k = 0; k < n; k++) ratio[k + 1] = ratio[k] * (2.0 * k + 1.0) / (2.0 * (k + 2.0));
    ratio_len = n + 1;
}

static int choose_left_size(int n) {
    if (n <= EXACT_MAX) {
        uint64_t r = random_below(catalan[n]);
        for (int k = 0; k < n - 1; k++) {
            uint64_t w = catalan[k] * catalan[n - 1 - k];
            if (r < w) return k;
            r -= w;
        }
        return n - 1;
    }
    /* 큰 n은 실수로 계산하므로 반올림 오차만큼은 정확하지 않다 */
    double r = (double)(random_bits() >> 11) / 9007199254740992.0 * 4.0 * ratio[n];
    for (int k = 0; k < n - 1; k++) {
        double w = ratio[k] * ratio[n - 1 - k];
        if (r < w) return k;
        r -= w;
    }
    return n - 1;
}

static TNode *build(int n) {
    if (n == 0) return NULL;
    int k = choose_left_size(n);
    TNode *node = xmalloc(sizeof *node);
    node->left = build(k);
    node->right = build(n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (!catalan_ready) prepare_catalan();
    if (n > EXACT_MAX) prepare_ratio(n);
    return build(n);
}
