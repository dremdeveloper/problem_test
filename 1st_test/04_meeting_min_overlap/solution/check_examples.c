/*
 * 문제 04: 몸풀기 반례, 원고 정답의 11개 반례, 처음 한 번만 세는 규칙의 9개 반례를 확인합니다.
 */
#include <stdio.h>
#include "greedy_rules.h"

static void load(Meetings* m, int n, const int s[], const int e[]) {
    m->n = n;
    for (int i = 0; i < n; i++) { m->start[i] = s[i]; m->end[i] = e[i]; }
    build_overlaps(m);
}

static void report(const char* name, Meetings* m) {
    int sb, sw;
    static_rule(m, &sb, &sw);
    printf("%s\n", name);
    printf("  겹치는 수:");
    for (int i = 0; i < m->n; i++) printf(" %d", popcount(m->adj[i]));
    printf("\n  최적해 %d개 | 다시 세는 규칙 %d~%d개 | 처음 한 번만 세는 규칙 %d~%d개 (동점 처리에 따른 범위)\n",
           optimal_count(m), recount_rule(m, (1 << m->n) - 1, 0), recount_rule(m, (1 << m->n) - 1, 1), sw, sb);
}

/* 짧은 회의부터 / 일찍 시작하는 회의부터 고르는 몸풀기 기준 */
static int pick_by(const Meetings* m, int by_length) {
    int order[MAX_MEETINGS];
    for (int i = 0; i < m->n; i++) order[i] = i;
    for (int i = 0; i < m->n; i++)
        for (int j = i + 1; j < m->n; j++) {
            int ki = by_length ? m->end[order[i]] - m->start[order[i]] : m->start[order[i]];
            int kj = by_length ? m->end[order[j]] - m->start[order[j]] : m->start[order[j]];
            if (kj < ki) { int t = order[i]; order[i] = order[j]; order[j] = t; }
        }
    int picked = 0, count = 0;
    for (int k = 0; k < m->n; k++) {
        int v = order[k];
        if (!(m->adj[v] & picked)) { picked |= 1 << v; count++; }
    }
    return count;
}

int main(void) {
    Meetings m;

    int ws[] = {0, 5, 3}, we[] = {4, 9, 6};     /* 짧은 회의 [3,6)이 두 회의를 막음 */
    load(&m, 3, ws, we);
    printf("몸풀기 1 [0,4) [5,9) [3,6): 짧은 회의부터 %d개, 최적 %d개\n", pick_by(&m, 1), optimal_count(&m));
    int es[] = {0, 1, 3}, ee[] = {10, 2, 4};    /* 일찍 시작하는 긴 회의가 두 회의를 막음 */
    load(&m, 3, es, ee);
    printf("몸풀기 2 [0,10) [1,2) [3,4): 일찍 시작하는 회의부터 %d개, 최적 %d개\n\n", pick_by(&m, 0), optimal_count(&m));

    int s11[] = {0, 3, 6, 9, 1, 1, 1, 4, 7, 7, 7};
    int e11[] = {2, 5, 8, 11, 4, 4, 4, 7, 10, 10, 10};
    load(&m, 11, s11, e11);
    report("원고 정답의 회의 11개", &m);

    int s9[] = {0, 1, 2, 4, 7, 9, 11, 12, 14};
    int e9[] = {3, 5, 6, 8, 10, 13, 15, 16, 17};
    load(&m, 9, s9, e9);
    report("\n처음 한 번만 세는 규칙의 회의 9개 반례", &m);
    return 0;
}
