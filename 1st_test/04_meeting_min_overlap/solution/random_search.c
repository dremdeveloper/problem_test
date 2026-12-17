/*
 * 문제 04: 무작위로 만든 회의 배치에서 반례가 얼마나 자주 나오는지 셉니다.
 * 회의 수는 9~12개, 시작 시각과 길이는 무작위입니다.
 */
#include <stdio.h>
#include "greedy_rules.h"

static unsigned long long rng_state = 2463534242ULL;
static int random_int(int bound) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return (int)(rng_state % (unsigned long long)bound);
}

int main(void) {
    const int TRIALS = 1000000;
    Meetings m;
    long long recount_cex = 0, static_cex = 0;
    for (int t = 0; t < TRIALS; t++) {
        m.n = 9 + random_int(4);
        for (int i = 0; i < m.n; i++) {
            m.start[i] = random_int(30);
            m.end[i] = m.start[i] + 1 + random_int(8);
        }
        build_overlaps(&m);
        int opt = optimal_count(&m);
        if (recount_rule(&m, (1 << m.n) - 1, 1) < opt) recount_cex++;
        int sb, sw;
        static_rule(&m, &sb, &sw);
        if (sb < opt) static_cex++;
    }
    printf("무작위 배치 %d개(회의 9~12개): 다시 세는 규칙 반례 %lld개, 처음 한 번만 세는 규칙 반례 %lld개\n",
           TRIALS, recount_cex, static_cex);
    return 0;
}
