/*
 * 문제 16 확인 도구: 표준 도시에서 찾은 경로가 정말 최단 경로인지 확인합니다.
 *
 * 경로 파일 형식: 지나는 교차로를 출발부터 도착까지 한 줄에 하나씩 "행 열"로 적습니다.
 * 실행: ./check16 경로파일                    출발 (0, 0), 도착 (999, 999)
 *       ./check16 경로파일 250 250 750 750    출발과 도착을 바꿔서
 *       ./check16 경로파일 0 0 99 99 100      한 변이 100인 작은 도시에서
 *       ./check16 경로파일 250 250 750 750 1000 50   도로 시간이 50 ~ 100인 도시에서(gen16 1000 50)
 * 통과 조건: 출발에서 시작해 도착에서 끝나고, 이어진 두 교차로가 모두 이웃이며,
 *           도로 시간의 합이 이 도구가 다익스트라로 구한 최단 시간과 같습니다.
 */
#include <stdio.h>
#include "city16.h"

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 6 && argc != 7 && argc != 8) { fprintf(stderr, "사용법: %s 경로파일 [출발행 출발열 도착행 도착열 [한변 [가장짧은도로시간]]]\n", argv[0]); return 2; }
    int side = argc >= 7 ? atoi(argv[6]) : 1000;
    int sr = 0, sc = 0, tr = side - 1, tc = side - 1;
    if (argc >= 6) { sr = atoi(argv[2]); sc = atoi(argv[3]); tr = atoi(argv[4]); tc = atoi(argv[5]); }
    if (side < 2 || side > 2000 || sr < 0 || sc < 0 || tr < 0 || tc < 0 || sr >= side || sc >= side || tr >= side || tc >= side) {
        fprintf(stderr, "좌표나 한 변이 범위를 벗어났습니다\n"); return 2;
    }
    int low = argc == 8 ? atoi(argv[7]) : 1;
    if (low < 1 || low > 100) { fprintf(stderr, "가장 짧은 도로 시간은 1 ~ 100\n"); return 2; }
    build_city(side, low, NULL);
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    int r, c, pr = -1, pc = -1, count = 0, ok = 1;
    long long total = 0;
    while (fscanf(f, "%d %d", &r, &c) == 2) {
        if (r < 0 || c < 0 || r >= side || c >= side) { ok = 0; printf("도시 밖 교차로 (%d, %d)\n", r, c); break; }
        if (count == 0 && (r != sr || c != sc)) { ok = 0; printf("출발 교차로가 (%d, %d)가 아닙니다\n", sr, sc); }
        if (count > 0) {
            int a = pr * side + pc, b = r * side + c, w = -1;
            for (int e = city_first[a]; e >= 0; e = city_next[e]) if (city_to[e] == b) w = city_w[e];
            if (w < 0) { ok = 0; printf("%d번째 교차로 (%d, %d)는 앞 교차로의 이웃이 아닙니다\n", count + 1, r, c); break; }
            total += w;
        }
        pr = r; pc = c; count++;
    }
    fclose(f);
    if (count == 0) { printf("경로가 비어 있습니다\n결과: 실패\n"); return 1; }
    if (ok && (pr != tr || pc != tc)) { ok = 0; printf("마지막 교차로가 (%d, %d)가 아닙니다\n", tr, tc); }
    int *dist = malloc(sizeof(int) * city_V), *prev = malloc(sizeof(int) * city_V);
    city_dijkstra(sr * side + sc, dist, prev);
    int best = dist[tr * side + tc];
    printf("경로: 교차로 %d개, 도로 시간 합 %lld, 최단 시간 %d\n", count, total, best);
    if (ok && total != best) { ok = 0; printf("도로 시간 합이 최단 시간보다 %lld 깁니다\n", total - best); }
    printf("결과: %s\n", ok ? "통과" : "실패");
    return ok ? 0 : 1;
}
