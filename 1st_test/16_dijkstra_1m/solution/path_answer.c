/*
 * 문제 16 답안 예: 표준 도시에서 힙 다익스트라로 최단 경로를 찾아 check16 형식으로 출력합니다.
 * 실행: ./path_answer > path.txt && ./check16 path.txt
 *       ./path_answer 300 300 700 700 > path2.txt && ./check16 path2.txt 300 300 700 700
 *       ./path_answer 0 0 99 99 100 > small.txt && ./check16 small.txt 0 0 99 99 100
 * 걸린 시간과 최단 시간은 표준 오류에 씁니다.
 */
#include <stdio.h>
#include <time.h>
#include "../check/city16.h"

int main(int argc, char **argv)
{
    int side = argc == 6 ? atoi(argv[5]) : 1000;
    int sr = 0, sc = 0, tr = side - 1, tc = side - 1;
    if (argc >= 5) { sr = atoi(argv[1]); sc = atoi(argv[2]); tr = atoi(argv[3]); tc = atoi(argv[4]); }
    build_standard_city(side, NULL);
    int *dist = malloc(sizeof(int) * city_V), *prev = malloc(sizeof(int) * city_V);
    clock_t t = clock();
    city_dijkstra(sr * side + sc, dist, prev);
    double sec = (double)(clock() - t) / CLOCKS_PER_SEC;
    int target = tr * side + tc, len = 0;
    int *path = malloc(sizeof(int) * city_V);
    for (int v = target; v != -1; v = prev[v]) path[len++] = v;
    for (int i = len - 1; i >= 0; i--) printf("%d %d\n", path[i] / side, path[i] % side);
    fprintf(stderr, "최단 시간 %d, 교차로 %d개, 다익스트라 %.3f초\n", dist[target], len, sec);
    return 0;
}
