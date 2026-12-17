/*
 * 문제 16 표준 도시: 누구나 같은 도시에서 결과를 비교할 수 있도록 도로 시간을 정해 둡니다.
 * solution/dijkstra_compare.c와 같은 난수(씨앗 99)와 같은 순서로 도로 시간을 붙이므로,
 * 한 변이 같으면 두 프로그램의 도시는 똑같습니다.
 *
 * 교차로 (r, c)의 번호는 r × side + c이고, 오른쪽과 아래쪽 이웃 사이에 양방향 도로가 있습니다.
 * 도로 시간은 1 ~ 100입니다. A* 추가 실험용으로 가장 짧은 도로 시간을 바꿀 수 있습니다
 * (build_city의 low. 50을 주면 50 ~ 100). 표준 도시는 low가 1입니다.
 */
#ifndef CITY16_H
#define CITY16_H
#include <stdlib.h>

static int city_side, city_V, city_E;
static int *city_first, *city_next, *city_to, *city_w;

static unsigned long long city_rng = 99;
static unsigned int city_random(void)
{
    city_rng ^= city_rng << 13;
    city_rng ^= city_rng >> 7;
    city_rng ^= city_rng << 17;
    return (unsigned int)(city_rng >> 16);
}

static void city_add(int a, int b, int w)
{
    city_to[city_E] = b; city_w[city_E] = w;
    city_next[city_E] = city_first[a]; city_first[a] = city_E++;
}

/* 한 변이 side인 표준 도시를 만듭니다. 콜백 road(a, b, w)가 있으면 도로마다 한 번씩 부릅니다. */
static void build_city(int side, int low, void (*road)(int, int, int))
{
    city_side = side; city_V = side * side; city_E = 0; city_rng = 99;
    city_first = malloc(sizeof(int) * city_V);
    city_next = malloc(sizeof(int) * 4 * (size_t)city_V);
    city_to = malloc(sizeof(int) * 4 * (size_t)city_V);
    city_w = malloc(sizeof(int) * 4 * (size_t)city_V);
    for (int i = 0; i < city_V; i++) city_first[i] = -1;
    for (int r = 0; r < side; r++)
        for (int c = 0; c < side; c++) {
            int v = r * side + c;
            if (c + 1 < side) { int w = low + (int)(city_random() % (unsigned)(101 - low)); city_add(v, v + 1, w); city_add(v + 1, v, w); if (road) road(v, v + 1, w); }
            if (r + 1 < side) { int w = low + (int)(city_random() % (unsigned)(101 - low)); city_add(v, v + side, w); city_add(v + side, v, w); if (road) road(v, v + side, w); }
        }
}

__attribute__((unused)) static void build_standard_city(int side, void (*road)(int, int, int)) { build_city(side, 1, road); }

/* 08장 방식의 최소 힙으로 다익스트라를 돌려 dist와 prev를 채웁니다(낡은 항목은 건너뜀). */
typedef struct { int key, vertex; } CityHeapItem;
__attribute__((unused)) static void city_dijkstra(int source, int *dist, int *prev)
{
    CityHeapItem *heap = malloc(sizeof(CityHeapItem) * (4 * (size_t)city_V + 2));
    char *done = calloc((size_t)city_V, 1);
    int size = 0;
    for (int i = 0; i < city_V; i++) { dist[i] = 0x3fffffff; prev[i] = -1; }
    dist[source] = 0;
    heap[++size] = (CityHeapItem){ 0, source };
    while (size > 0) {
        CityHeapItem top = heap[1];
        heap[1] = heap[size--];
        for (int i = 1;;) {
            int l = 2 * i, r = l + 1, m = i;
            if (l <= size && heap[l].key < heap[m].key) m = l;
            if (r <= size && heap[r].key < heap[m].key) m = r;
            if (m == i) break;
            CityHeapItem t = heap[i]; heap[i] = heap[m]; heap[m] = t; i = m;
        }
        int u = top.vertex;
        if (done[u]) continue;
        done[u] = 1;
        for (int e = city_first[u]; e >= 0; e = city_next[e]) {
            int v = city_to[e], nd = dist[u] + city_w[e];
            if (nd < dist[v]) {
                dist[v] = nd; prev[v] = u;
                int i = ++size;
                heap[i] = (CityHeapItem){ nd, v };
                while (i > 1 && heap[i / 2].key > heap[i].key) { CityHeapItem t = heap[i]; heap[i] = heap[i / 2]; heap[i / 2] = t; i /= 2; }
            }
        }
    }
    free(heap); free(done);
}
#endif
