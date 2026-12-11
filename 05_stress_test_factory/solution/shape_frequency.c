/*
 * 문제 05: 노드 3개, 4개짜리 트리 모양이 각각 몇 번 나오는지 셉니다.
 */
#include <stdio.h>
#include <string.h>
#include "random_tree.h"

#define TRIALS 140000

static void count_shapes(int n, int uniform) {
    char names[64][128];
    int counts[64] = {0};
    int kinds = 0;
    for (int t = 0; t < TRIALS; t++) {
        Node* tree = uniform ? uniform_tree(n) : random_insert_tree(n);
        char s[128];
        int len = shape_string(tree, s);
        s[len] = '\0';
        free_tree(tree);
        int i;
        for (i = 0; i < kinds; i++) if (strcmp(names[i], s) == 0) break;
        if (i == kinds) { strcpy(names[kinds], s); kinds++; }
        counts[i]++;
    }
    double expected = (double)TRIALS / catalan[n];
    double chi = 0, lo = 1, hi = 0;
    for (int i = 0; i < kinds; i++) {
        double p = (double)counts[i] / TRIALS;
        if (p < lo) lo = p;
        if (p > hi) hi = p;
        chi += (counts[i] - expected) * (counts[i] - expected) / expected;
    }
    printf("노드 %d개, %s: 모양 %d가지(전체 %llu가지), 비율 최소 %.4f 최대 %.4f, 카이제곱 %.1f\n",
           n, uniform ? "카탈란 방법" : "무작위 삽입", kinds, catalan[n], lo, hi, chi);
    if (n == 3) {
        for (int i = 0; i < kinds; i++) printf("    %-22s %.4f\n", names[i], (double)counts[i] / TRIALS);
    }
}

int main(void) {
    init_catalan();
    for (int n = 3; n <= 4; n++) {
        count_shapes(n, 0);
        count_shapes(n, 1);
    }
    printf("(카이제곱: 모양이 고르게 나올 때 자유도 4는 약 9.5, 자유도 13은 약 22.4를 넘을 확률이 5%%)\n");
    return 0;
}
