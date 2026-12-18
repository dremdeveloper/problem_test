/* 문제 05 모양이 균등한 무작위 이진 트리 생성기
 * 왼쪽 서브트리 크기 k를 C(k) * C(n-1-k) / C(n)의 확률로 고른다(C는 카탈란 수).
 * 난수는 rand()에서 얻으므로 부르는 쪽에서 srand(시드)로 같은 트리를 다시 만들 수 있다. */
#include <stdint.h>
#include <stdlib.h>
#include "tree_iface.h"

#define MAX_EXACT 35 /* C(35)까지는 64비트 정수로 정확히 계산한다 */

static uint64_t catalan[MAX_EXACT + 1];

static void initCatalan(void) {
    if (catalan[0] != 0) return;
    catalan[0] = 1;
    for (int n = 1; n <= MAX_EXACT; n++) {
        uint64_t sum = 0;
        for (int k = 0; k < n; k++) sum += catalan[k] * catalan[n - 1 - k];
        catalan[n] = sum;
    }
}

static uint64_t random64(void) {
    uint64_t x = 0;
    for (int i = 0; i < 5; i++) x = (x << 15) | (uint64_t)(rand() & 0x7fff);
    return x;
}

/* 0 이상 bound 미만의 정수를 치우침 없이 뽑는다 */
static uint64_t randomBelow(uint64_t bound) {
    uint64_t limit = UINT64_MAX - UINT64_MAX % bound;
    uint64_t x;
    do {
        x = random64();
    } while (x >= limit);
    return x % bound;
}

static int pickLeftSize(int n) {
    if (n <= MAX_EXACT) {
        uint64_t r = randomBelow(catalan[n]);
        for (int k = 0; k < n - 1; k++) {
            uint64_t ways = catalan[k] * catalan[n - 1 - k];
            if (r < ways) return k;
            r -= ways;
        }
        return n - 1;
    }
    /* 큰 n은 같은 확률을 이웃한 항의 비로 계산한다(double 오차만큼의 근사) */
    double u = (double)(random64() >> 11) / 9007199254740992.0;
    double p = (n + 1.0) / (2.0 * (2.0 * n - 1.0));
    for (int k = 0; k < n - 1; k++) {
        if (u < p) return k;
        u -= p;
        p *= 2.0 * (2.0 * k + 1.0) / (k + 2.0);
        p *= (double)(n - k) / (2.0 * (2.0 * (n - k) - 3.0));
    }
    return n - 1;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    initCatalan();
    TNode *node = malloc(sizeof *node);
    if (node == NULL) abort();
    int k = pickLeftSize(n);
    node->left = random_tree(k);
    node->right = random_tree(n - 1 - k);
    return node;
}
