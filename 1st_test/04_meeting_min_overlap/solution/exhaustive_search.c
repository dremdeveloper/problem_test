/*
 * 문제 04: 회의 N개의 모든 배치를 조사해 두 규칙의 반례가 몇 개인지 셉니다.
 *
 * 배치 만들기: 시간을 한 칸씩 진행하며 매 칸에 '새 회의 시작' 또는 '진행 중인 회의 하나 끝'을
 * 정합니다. 회의 번호는 시작한 순서대로 붙이므로 같은 배치를 두 번 세지 않습니다.
 * 모든 끝점이 서로 다른 배치만 만들며, 반열린 구간에서 끝점이 겹치는 배치는
 * 끝을 시작보다 먼저 두는 배치와 겹침 관계가 같아서 빠지는 경우가 없습니다.
 * 중간에 진행 중인 회의가 하나도 없으면 서로 이어지지 않은 두 덩어리가 되므로 건너뜁니다
 * (두 덩어리로 나뉜 반례는 더 작은 덩어리에 이미 반례가 있습니다).
 *
 * 사용법: ./exhaustive_search 최소N 최대N
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "greedy_rules.h"

static Meetings cur;
static long long arrangements, recount_counter, static_counter;
static int printed_recount, printed_static;

static void print_meetings(const char* label, const Meetings* m, int opt, int got) {
    printf("  %s 첫 반례:", label);
    for (int i = 0; i < m->n; i++) printf(" [%d,%d)", m->start[i], m->end[i]);
    printf("  최적 %d개, 동점 처리를 가장 유리하게 해도 %d개\n", opt, got);
}

static void check_arrangement(void) {
    arrangements++;
    build_overlaps(&cur);
    int opt = optimal_count(&cur);
    int recount_best = recount_rule(&cur, (1 << cur.n) - 1, 1);
    if (recount_best < opt) {
        recount_counter++;
        if (!printed_recount) { printed_recount = 1; print_meetings("다시 세는 규칙", &cur, opt, recount_best); }
    }
    int static_best, static_worst;
    static_rule(&cur, &static_best, &static_worst);
    if (static_best < opt) {
        static_counter++;
        if (!printed_static) { printed_static = 1; print_meetings("처음 한 번만 세는 규칙", &cur, opt, static_best); }
    }
}

static void generate(int t, int opened, int open_mask) {
    if (opened == cur.n && !open_mask) { check_arrangement(); return; }
    if (t > 0 && !open_mask) return;                 /* 이어지지 않은 배치 */
    if (opened < cur.n) {
        cur.start[opened] = t;
        generate(t + 1, opened + 1, open_mask | (1 << opened));
    }
    for (int v = 0; v < opened; v++) {
        if ((open_mask >> v) & 1) {
            int next_mask = open_mask & ~(1 << v);
            if (!next_mask && opened < cur.n) continue;
            cur.end[v] = t;
            generate(t + 1, opened, next_mask);
        }
    }
}

int main(int argc, char** argv) {
    int from = argc > 1 ? atoi(argv[1]) : 3;
    int to = argc > 2 ? atoi(argv[2]) : 9;
    for (int n = from; n <= to; n++) {
        clock_t t = clock();
        cur.n = n;
        arrangements = recount_counter = static_counter = 0;
        printed_recount = printed_static = 0;
        generate(0, 0, 0);
        printf("회의 %d개: 이어진 배치 %lld가지, 다시 세는 규칙 반례 %lld가지, 처음 한 번만 세는 규칙 반례 %lld가지 (%.1f초)\n",
               n, arrangements, recount_counter, static_counter, (double)(clock() - t) / CLOCKS_PER_SEC);
        fflush(stdout);
    }
    return 0;
}
