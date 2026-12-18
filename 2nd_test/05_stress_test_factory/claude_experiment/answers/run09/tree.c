/* 문제 05: 노드 n개짜리 이진 트리를 모든 모양이 같은 확률로 나오게 만든다.
 * n <= 35: 왼쪽 크기 k를 C(k)*C(n-1-k)/C(n)의 확률로 고르는 재귀(64비트 정수로 정확).
 * n >  35: 카탈란 수가 커지므로 레미(Remy)의 방법을 쓴다. 이쪽도 정확히 균등하다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tree_iface.h"

#define CAT_MAX 35

/* 같은 실행을 되풀이할 수 있게 시드를 고정한다. 바꾸려면 이 값을 고친다. */
static uint64_t rngState = 20261218ULL;

static uint64_t nextRandom(void) { /* splitmix64 */
    uint64_t z = (rngState += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* 0 이상 bound 미만의 정수를 치우침 없이 고른다(bound >= 1). */
static uint64_t randomBelow(uint64_t bound) {
    uint64_t reject = (0 - bound) % bound; /* 2^64 mod bound */
    uint64_t r;
    do {
        r = nextRandom();
    } while (r < reject);
    return r % bound;
}

static void *allocOrDie(size_t size) {
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    return p;
}

static TNode *newNode(void) {
    TNode *t = allocOrDie(sizeof *t);
    t->left = t->right = NULL;
    return t;
}

static uint64_t cat[CAT_MAX + 1];

static void initCatalan(void) {
    if (cat[0] != 0) return;
    cat[0] = 1;
    for (int n = 1; n <= CAT_MAX; n++)
        for (int k = 0; k < n; k++)
            cat[n] += cat[k] * cat[n - 1 - k];
}

static TNode *buildSmall(int n) {
    if (n <= 0) return NULL;
    uint64_t r = randomBelow(cat[n]);
    int k = 0;
    for (;;) {
        uint64_t w = cat[k] * cat[n - 1 - k];
        if (r < w) break;
        r -= w;
        k++;
    }
    TNode *t = newNode();
    t->left = buildSmall(k);
    t->right = buildSmall(n - 1 - k);
    return t;
}

/* link[0]은 루트, 홀수 번호 2m-1은 내부 노드(자식은 link[2m-1], link[2m]), 짝수 번호는 잎. */
static TNode *buildLarge(int n) {
    size_t size = 2 * (size_t)n + 1;
    size_t *link = allocOrDie(size * sizeof *link);
    TNode **node = allocOrDie((size_t)n * sizeof *node);
    link[0] = 0;
    for (size_t m = 1; m <= (size_t)n; m++) {
        uint64_t x = randomBelow(4 * (uint64_t)(m - 1) + 2);
        size_t b = (size_t)(x & 1);
        size_t k = (size_t)(x >> 1);
        link[2 * m - b] = 2 * m;
        link[2 * m - 1 + b] = link[k];
        link[k] = 2 * m - 1;
    }
    for (int i = 0; i < n; i++) node[i] = newNode();
    for (size_t m = 1; m <= (size_t)n; m++) {
        size_t l = link[2 * m - 1], r = link[2 * m];
        if (l & 1) node[m - 1]->left = node[l / 2];
        if (r & 1) node[m - 1]->right = node[r / 2];
    }
    TNode *root = node[link[0] / 2];
    free(node);
    free(link);
    return root;
}

TNode *random_tree(int n) {
    if (n <= 0) return NULL;
    if (n <= CAT_MAX) {
        initCatalan();
        return buildSmall(n);
    }
    return buildLarge(n);
}
