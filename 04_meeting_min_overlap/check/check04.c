/*
 * 문제 04 확인 도구: 회의 목록이 "겹치는 수가 가장 적은 회의부터" 기준의 반례인지 판정합니다.
 *
 * 파일 형식: 첫 줄에 회의 수(16 이하), 다음 줄부터 한 줄에 회의 하나, "시작 끝" 두 정수(시작 < 끝).
 *           회의는 반열린 구간 [시작, 끝)입니다. 한 회의가 끝나는 시각에 다른 회의가 시작하면 겹치지 않습니다.
 * 실행:     ./check04 파일             최적해의 회의 수와 두 규칙이 고를 수 있는 회의 수의 범위를 출력
 *           ./check04 --closed 파일    끝나는 시각과 시작 시각이 같을 때도 겹친다고 보고 계산
 *
 * 판정: 회의가 12개 이하이고, 다시 세는 규칙(본 문제의 규칙)이 동점을 어떻게 처리해도
 *       (범위의 가장 큰 값까지) 최적해보다 적게 고르면 반례입니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greedy_rules.h"

int main(int argc, char **argv)
{
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--closed") == 0) g_closed = 1;
        else if (!path) path = argv[i];
        else path = NULL, i = argc;
    }
    if (!path) { fprintf(stderr, "사용법: %s [--closed] 파일\n", argv[0]); return 2; }
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    Meetings m;
    int s, e, bad = 0;
    if (fscanf(f, "%d", &m.n) != 1 || m.n < 1 || m.n > MAX_MEETINGS) {
        printf("첫 줄에 회의 수(1~%d)가 있어야 합니다.\n결과: 반례 아님\n", MAX_MEETINGS);
        fclose(f); return 1;
    }
    for (int i = 0; i < m.n; i++) {
        if (fscanf(f, "%d %d", &s, &e) != 2) { bad = 2; break; }
        if (s >= e) bad = 1;
        m.start[i] = s; m.end[i] = e;
    }
    fclose(f);
    if (bad == 2) { printf("회의 수만큼 '시작 끝' 줄이 없습니다.\n결과: 반례 아님\n"); return 1; }
    if (bad) { printf("시작 < 끝이 아닌 회의가 있습니다.\n결과: 반례 아님\n"); return 1; }
    build_overlaps(&m);
    int opt = optimal_count(&m);
    int rbest = recount_rule(&m, (1 << m.n) - 1, 1), rworst = recount_rule(&m, (1 << m.n) - 1, 0);
    int sbest, sworst;
    static_rule(&m, &sbest, &sworst);
    printf("회의 %d개(%s), 최적해 %d개\n", m.n, g_closed ? "닫힌 구간" : "반열린 구간", opt);
    printf("다시 세는 규칙: 동점 처리에 따라 %d ~ %d개%s\n", rworst, rbest, rbest < opt ? " (반례)" : "");
    printf("처음 한 번만 세는 규칙: 동점 처리에 따라 %d ~ %d개%s\n", sworst, sbest, sbest < opt ? " (반례)" : "");
    int counter = rbest < opt && m.n <= 12;
    if (rbest < opt && m.n > 12) printf("반례이지만 회의가 12개를 넘어 조건에 맞지 않습니다.\n");
    else if (!counter && rworst < opt) printf("다시 세는 규칙은 동점 처리에 따라서만 최적해를 놓칩니다(가장 큰 값까지 최적해보다 작아야 반례입니다).\n");
    printf("결과: %s\n", counter ? "반례" : "반례 아님");
    return counter ? 0 : 1;
}
