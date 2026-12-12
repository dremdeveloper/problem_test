/*
 * 문제 05 참고 답안: 모든 모양이 같은 확률로 나오는 무작위 이진 트리
 * 왼쪽 서브트리의 노드 수 k를 C(k) × C(n - 1 - k) / C(n)의 확률로 고른 뒤 양쪽을 재귀로 만듭니다.
 * (C(n)은 카탈란 수, 노드 n개짜리 이진 트리 모양의 수)
 * 확인: gcc -O2 ../check/harness05.c uniform_tree_ref.c -o check05 -lm && ./check05
 */
#include <stdlib.h>
#include "../check/tree05.h"

static unsigned long long rng = 0x9E3779B97F4A7C15ULL;
static unsigned long long next_u64(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

static unsigned long long C[34];
static int ready = 0;

TreeNode *random_tree(int n)
{
    if (!ready) {
        C[0] = 1;
        for (int m = 1; m <= 33; m++) { C[m] = 0; for (int k = 0; k < m; k++) C[m] += C[k] * C[m - 1 - k]; }
        ready = 1;
    }
    if (n <= 0) return NULL;
    unsigned long long r = next_u64() % C[n];
    int k = 0;
    while (r >= C[k] * C[n - 1 - k]) { r -= C[k] * C[n - 1 - k]; k++; }
    TreeNode *root = malloc(sizeof *root);
    root->key = 0;
    root->left = random_tree(k);
    root->right = random_tree(n - 1 - k);
    return root;
}
