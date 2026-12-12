/*
 * 문제 04 확인 도구: 회의 목록이 "겹치는 수가 가장 적은 회의부터" 기준의 반례인지 판정합니다.
 *
 * 파일 형식: 한 줄에 회의 하나, "시작 끝" 두 정수(시작 < 끝). 회의는 반열린 구간 [시작, 끝)입니다.
 *           그래서 한 회의가 끝나는 시각에 다른 회의가 시작하면 겹치지 않는다고 봅니다.
 * 실행:     ./check04 파일             본 문제의 규칙(고를 때마다 남은 회의끼리 겹치는 수를 다시 셈)
 *           ./check04 --static 파일    처음 한 번만 세는 규칙
 *
 * 판정: 회의가 12개 이하이고, 동점을 어떻게 처리해도(가장 운 좋게 골라도) 규칙이 고른 수가
 *       끝나는 시각 기준 그리디(최적해)보다 작으면 반례입니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greedy_rules.h"

int main(int argc, char **argv)
{
    int use_static = argc == 3 && strcmp(argv[1], "--static") == 0;
    if (!(argc == 2 || use_static)) { fprintf(stderr, "사용법: %s [--static] 파일\n", argv[0]); return 2; }
    FILE *f = fopen(argv[argc - 1], "r");
    if (!f) { perror(argv[argc - 1]); return 2; }
    Meetings m; m.n = 0;
    int s, e, bad = 0;
    while (fscanf(f, "%d %d", &s, &e) == 2) {
        if (m.n == MAX_MEETINGS) { m.n++; break; }
        if (s >= e) bad = 1;
        m.start[m.n] = s; m.end[m.n] = e; m.n++;
    }
    fclose(f);
    if (m.n > 12) { printf("회의가 12개를 넘습니다.\n결과: 반례 아님\n"); return 1; }
    if (m.n == 0 || bad) { printf("회의가 없거나 시작 < 끝이 아닌 회의가 있습니다.\n결과: 반례 아님\n"); return 1; }
    build_overlaps(&m);
    int opt = optimal_count(&m), best, worst;
    if (use_static) static_rule(&m, &best, &worst);
    else { best = recount_rule(&m, (1 << m.n) - 1, 1); worst = recount_rule(&m, (1 << m.n) - 1, 0); }
    printf("회의 %d개, 최적해 %d개\n", m.n, opt);
    printf("%s 규칙: 동점 처리에 따라 %d ~ %d개\n", use_static ? "처음 한 번만 세는" : "다시 세는", worst, best);
    int counter = best < opt;
    if (!counter && worst < opt) printf("동점 처리에 따라서만 최적해를 놓칩니다(어느 쪽을 골라도 놓쳐야 반례입니다).\n");
    printf("결과: %s\n", counter ? "반례" : "반례 아님");
    return counter ? 0 : 1;
}
