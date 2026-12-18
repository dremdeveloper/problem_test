/* 문제 05 노드 n개짜리 이진 트리의 모양을 균등하게 뽑는 생성기
 * 왼쪽 크기 k를 C(k) * C(n-1-k) / C(n)의 확률로 고른다(C는 카탈란 수).
 * 난수는 rand( )에서 씨앗을 받아 만들므로 srand( )의 시드가 같으면 같은 트리가 나온다. */
#include <stdint.h>
#include <stdlib.h>
#include "tree_iface.h"

#define EXACT_MAX 35 /* C(35)까지는 uint64_t에 여유 있게 들어간다 */

static uint64_t catalanTable[EXACT_MAX + 1];

static void initCatalan(void) {
    if (catalanTable[0] != 0) return;
    catalanTable[0] = 1;
    for (int n = 1; n <= EXACT_MAX; n++) {
        uint64_t sum = 0;
        for (int k = 0; k < n; k++) sum += catalanTable[k] * catalanTable[n - 1 - k];
        catalanTable[n] = sum;
    }
}

/* splitmix64 */
static uint64_t nextRandom(uint64_t *state) {
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

/* 0 이상 bound 미만의 정수를 치우침 없이 뽑는다 */
static uint64_t randomBelow(uint64_t *state, uint64_t bound) {
    uint64_t reject = (0 - bound) % bound; /* 2^64 mod bound */
    uint64_t r;
    do {
        r = nextRandom(state);
    } while (r < reject);
    return r % bound;
}

static int pickLeftSize(uint64_t *state, int n) {
    if (n <= EXACT_MAX) {
        uint64_t r = randomBelow(state, catalanTable[n]);
        for (int k = 0; k < n - 1; k++) {
            uint64_t ways = catalanTable[k] * catalanTable[n - 1 - k];
            if (r < ways) return k;
            r -= ways;
        }
        return n - 1;
    }
    /* 큰 n은 같은 확률을 실수로 계산한다. C(k+1)/C(k) = 2(2k+1)/(k+2) */
    double u = (double)(nextRandom(state) >> 11) / 9007199254740992.0;
    double p = (n + 1.0) / (2.0 * (2.0 * n - 1.0)); /* k = 0일 때 C(n-1)/C(n) */
    for (int k = 0; k < n - 1; k++) {
        if (u < p) return k;
        u -= p;
        double up = 2.0 * (2.0 * k + 1.0) / (k + 2.0);
        double r = n - 2.0 - k; /* 오른쪽 크기가 r + 1에서 r로 줄어든다 */
        double down = 2.0 * (2.0 * r + 1.0) / (r + 2.0);
        p *= up / down;
    }
    return n - 1;
}

static TNode *buildTree(uint64_t *state, int n) {
    if (n <= 0) return NULL;
    TNode *node = malloc(sizeof *node);
    if (node == NULL) abort();
    int k = pickLeftSize(state, n);
    node->left = buildTree(state, k);
    node->right = buildTree(state, n - 1 - k);
    return node;
}

TNode *random_tree(int n) {
    initCatalan();
    uint64_t state = 0;
    for (int i = 0; i < 5; i++) state = (state << 15) ^ (uint64_t)rand();
    return buildTree(&state, n);
}
