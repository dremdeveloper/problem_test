/*
 * 문제 05 확인 도구: 독자가 만든 random_tree( )가 노드 수가 같은 모든 모양을
 * 같은 확률로 내는지 확인합니다.
 *
 * 노드 3개(모양 5가지), 4개(14가지), 5개(42가지)로 트리를 여러 번 만들어 모양마다 나온 횟수를 세고,
 * 카이제곱 값이 기준 이하인지 봅니다. 기준은 모든 모양이 정말 같은 확률일 때
 * 1,000번에 한 번꼴로만 넘는 값입니다(자유도 4, 13, 41에서 18.47, 34.53, 74.74).
 *
 * 컴파일: gcc -O2 harness05.c 내_트리.c -o check05 -lm
 *        (내_트리.c에는 #include "tree05.h"와 random_tree( )가 있고 main( )은 없어야 합니다)
 * 실행:   ./check05
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tree05.h"

#define TRIALS_PER_SHAPE 4000

static int count_nodes(const TreeNode *t) { return t ? 1 + count_nodes(t->left) + count_nodes(t->right) : 0; }
static void free_tree(TreeNode *t) { if (t) { free_tree(t->left); free_tree(t->right); free(t); } }

/* 모양을 번호 하나로 바꿉니다. 노드 n개짜리 모양을 0 ~ C(n)-1로 빠짐없이 한 번씩 셉니다.
 * 왼쪽 서브트리 노드 수 k가 작은 모양부터, 같은 k 안에서는 (왼쪽 번호, 오른쪽 번호) 순서로 셉니다. */
static long long catalan[12];
static long long shape_rank(const TreeNode *t, int n)
{
    if (n == 0) return 0;
    int k = count_nodes(t->left);
    long long base = 0;
    for (int j = 0; j < k; j++) base += catalan[j] * catalan[n - 1 - j];
    return base + shape_rank(t->left, k) * catalan[n - 1 - k] + shape_rank(t->right, n - 1 - k);
}

int main(void)
{
    catalan[0] = 1;
    for (int n = 1; n < 12; n++) { catalan[n] = 0; for (int k = 0; k < n; k++) catalan[n] += catalan[k] * catalan[n - 1 - k]; }
    const int sizes[3] = { 3, 4, 5 };
    const double limit[3] = { 18.47, 34.53, 74.74 };
    int all_ok = 1;
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        long long kinds = catalan[n], trials = kinds * TRIALS_PER_SHAPE;
        long long *cnt = calloc((size_t)kinds, sizeof *cnt);
        int wrong_size = 0;
        for (long long i = 0; i < trials; i++) {
            TreeNode *t = random_tree(n);
            if (count_nodes(t) != n) { wrong_size = 1; free_tree(t); break; }
            cnt[shape_rank(t, n)]++;
            free_tree(t);
        }
        if (wrong_size) { printf("노드 %d개: 노드 수가 %d개가 아닌 트리가 나왔습니다\n", n, n); all_ok = 0; free(cnt); continue; }
        double expected = (double)TRIALS_PER_SHAPE, chi = 0, lo = 1, hi = 0;
        for (long long i = 0; i < kinds; i++) {
            chi += (cnt[i] - expected) * (cnt[i] - expected) / expected;
            double p = (double)cnt[i] / trials;
            if (p < lo) lo = p;
            if (p > hi) hi = p;
        }
        int ok = chi <= limit[s];
        if (!ok) all_ok = 0;
        printf("노드 %d개: 모양 %lld가지, %lld번 생성, 모양별 비율 %.4f ~ %.4f (고르면 %.4f), 카이제곱 %.1f (기준 %.2f) %s\n",
               n, kinds, trials, lo, hi, 1.0 / kinds, chi, limit[s], ok ? "통과" : "실패");
        free(cnt);
    }
    printf("결과: %s\n", all_ok ? "통과" : "실패");
    return all_ok ? 0 : 1;
}
