/* 일부러 틀린 생성기: 무작위 순서로 키를 넣어 만든 트리(모양이 고르지 않음) */
#include "../check/tree_iface.h"
#include <stdlib.h>

typedef struct N {
    TNode t;
    int key;
} N;

TNode *random_tree(int n) {
    int k[32];
    for (int i = 0; i < n; i++)
        k[i] = i;
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1), x = k[i];
        k[i] = k[j];
        k[j] = x;
    }
    TNode *root = 0;
    for (int i = 0; i < n; i++) {
        N *a = malloc(sizeof *a);
        a->t.left = a->t.right = 0;
        a->key = k[i];
        TNode **p = &root;
        while (*p)
            p = k[i] < ((N *)*p)->key ? &(*p)->left : &(*p)->right;
        *p = &a->t;
    }
    return root;
}
