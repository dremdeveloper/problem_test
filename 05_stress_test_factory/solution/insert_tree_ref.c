/*
 * 문제 05 틀린 답의 예: 키 1 ~ n을 무작위 순서로 이진 탐색 트리에 삽입합니다.
 * AI가 흔히 주는 방법이지만 모양마다 나오는 확률이 다릅니다(노드 3개에서 균형 잡힌 모양이 1/3).
 * 확인 도구가 이 코드를 실패로 판정하는지 보려고 둔 파일입니다.
 */
#include <stdlib.h>
#include "../check/tree05.h"

static unsigned long long rng = 0x9E3779B97F4A7C15ULL;
static unsigned long long next_u64(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

static TreeNode *insert(TreeNode *t, int key)
{
    if (!t) { t = malloc(sizeof *t); t->key = key; t->left = t->right = NULL; return t; }
    if (key < t->key) t->left = insert(t->left, key); else t->right = insert(t->right, key);
    return t;
}

TreeNode *random_tree(int n)
{
    int keys[64];
    for (int i = 0; i < n; i++) keys[i] = i + 1;
    for (int i = n - 1; i > 0; i--) { int j = (int)(next_u64() % (unsigned long long)(i + 1)); int t = keys[i]; keys[i] = keys[j]; keys[j] = t; }
    TreeNode *t = NULL;
    for (int i = 0; i < n; i++) t = insert(t, keys[i]);
    return t;
}
