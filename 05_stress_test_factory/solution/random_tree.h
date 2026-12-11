/*
 * 문제 05: 무작위 이진 트리 두 가지
 *  - random_insert_tree( ): 키 1..n을 무작위 순서로 이진 탐색 트리에 삽입(AI가 흔히 주는 방법)
 *  - uniform_tree( ): 노드 n개짜리 모든 모양이 같은 확률로 나오는 방법
 *    왼쪽 서브트리 노드 수 k를 C(k) * C(n-1-k) / C(n)의 확률로 고른 뒤 양쪽을 재귀로 만듭니다.
 *    (C(n)은 카탈란 수, 노드 n개짜리 이진 트리 모양의 수)
 */
#ifndef RANDOM_TREE_H
#define RANDOM_TREE_H
#include <stdlib.h>

typedef struct Node {
    int key;
    struct Node *left, *right;
} Node;

static unsigned long long rng_state = 0x9E3779B97F4A7C15ULL;
static unsigned long long next_u64(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return rng_state;
}
static int random_int(int bound) { return (int)(next_u64() % (unsigned long long)bound); }

#define MAX_CATALAN 33
static unsigned long long catalan[MAX_CATALAN + 1];
static void init_catalan(void) {
    catalan[0] = 1;
    for (int n = 1; n <= MAX_CATALAN; n++) {
        catalan[n] = 0;
        for (int k = 0; k < n; k++) catalan[n] += catalan[k] * catalan[n - 1 - k];
    }
}

static Node* new_node(int key) {
    Node* p = malloc(sizeof(Node));
    p->key = key; p->left = p->right = NULL;
    return p;
}
static void free_tree(Node* t) { if (t) { free_tree(t->left); free_tree(t->right); free(t); } }
__attribute__((unused)) static int tree_size(const Node* t) { return t ? 1 + tree_size(t->left) + tree_size(t->right) : 0; }

/* 모양만 만들고 키는 0으로 둡니다. n <= MAX_CATALAN */
static Node* uniform_tree(int n) {
    if (n == 0) return NULL;
    /* [0, C(n)) 사이의 수를 뽑아 C(k)C(n-1-k)씩 차지하는 칸 중 어디에 떨어지는지로 k를 정함 */
    unsigned long long r = next_u64() % catalan[n];
    int k = 0;
    while (r >= catalan[k] * catalan[n - 1 - k]) { r -= catalan[k] * catalan[n - 1 - k]; k++; }
    Node* root = new_node(0);
    root->left = uniform_tree(k);
    root->right = uniform_tree(n - 1 - k);
    return root;
}

static Node* bst_insert(Node* t, int key) {
    if (!t) return new_node(key);
    if (key < t->key) t->left = bst_insert(t->left, key);
    else t->right = bst_insert(t->right, key);
    return t;
}
__attribute__((unused)) static Node* random_insert_tree(int n) {
    int* keys = malloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) keys[i] = i + 1;
    for (int i = n - 1; i > 0; i--) { int j = random_int(i + 1); int t = keys[i]; keys[i] = keys[j]; keys[j] = t; }
    Node* t = NULL;
    for (int i = 0; i < n; i++) t = bst_insert(t, keys[i]);
    free(keys);
    return t;
}

/* 모양을 "(왼쪽)(오른쪽)" 꼴 문자열로 바꿔 모양을 구별합니다. */
__attribute__((unused)) static int shape_string(const Node* t, char* out) {
    if (!t) { out[0] = '.'; return 1; }
    int len = 0;
    out[len++] = '(';
    len += shape_string(t->left, out + len);
    len += shape_string(t->right, out + len);
    out[len++] = ')';
    return len;
}

#endif
