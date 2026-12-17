/*
 * 문제 16: 바둑판 도시에서 다익스트라 두 가지(배열, 힙)와 A* 비교
 *
 * - side × side 바둑판, 이웃한 교차로 사이 도로는 양방향, 이동 시간 1~100 무작위
 * - 그래프는 인접 리스트(정점마다 간선 목록을 연결 리스트로)로 저장
 * - 배열 방식: 매번 아직 확정 안 된 정점 중 거리가 가장 작은 것을 배열 전체에서 찾음 O(V²)
 * - 힙 방식: 08장처럼 거리 순 최소 힙. 우선순위를 낮추는 연산이 없으므로 거리가 줄면 또 넣고,
 *            꺼낸 정점이 이미 확정됐으면 건너뜀. 건너뛰지 않는 판도 함께 잼 O(E log V)
 * - A*: 힙에 (지금까지 거리 + 남은 칸 수 × 도로최소시간)을 넣음. 남은 칸마다 적어도
 *       도로최소시간이 걸리므로 이 값은 실제 남은 시간보다 크지 않아 최단 경로를 보장합니다.
 *
 * 사용법: ./dijkstra_compare 한변길이 배열방식도돌릴지(0/1) [도로최소시간(기본 1)]
 *   도로 시간은 도로최소시간~100 사이에서 무작위로 정하고, A*의 기본 추정값은
 *   남은 칸 수 × 도로최소시간입니다(가장 빠른 도로로만 간다고 가정한 시간).
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define INF 0x3fffffff

static int side, V, E;
static int min_w = 1;                                     /* 도로 하나의 최소 이동 시간 */
static int *first_edge, *next_edge, *edge_to, *edge_w;   /* 인접 리스트 */
static int *dist, *prev;
static char *done;

static unsigned long long rng_state = 99;
static unsigned int next_random(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (unsigned int)(rng_state >> 16);
}

static void add_edge(int a, int b, int w)
{
    edge_to[E] = b; edge_w[E] = w;
    next_edge[E] = first_edge[a]; first_edge[a] = E++;
}

static void build_city(void)
{
    V = side * side; E = 0;
    int max_edges = 4 * V;
    first_edge = malloc(sizeof(int) * V);
    next_edge = malloc(sizeof(int) * max_edges);
    edge_to = malloc(sizeof(int) * max_edges);
    edge_w = malloc(sizeof(int) * max_edges);
    for (int i = 0; i < V; i++) first_edge[i] = -1;
    for (int r = 0; r < side; r++)
        for (int c = 0; c < side; c++) {
            int v = r * side + c;
            if (c + 1 < side) { int w = min_w + next_random() % (101 - min_w); add_edge(v, v + 1, w); add_edge(v + 1, v, w); }
            if (r + 1 < side) { int w = min_w + next_random() % (101 - min_w); add_edge(v, v + side, w); add_edge(v + side, v, w); }
        }
    dist = malloc(sizeof(int) * V);
    prev = malloc(sizeof(int) * V);
    done = malloc(V);
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* ---------- 배열 방식 ---------- */
static void dijkstra_array(int source)
{
    for (int i = 0; i < V; i++) { dist[i] = INF; done[i] = 0; prev[i] = -1; }
    dist[source] = 0;
    for (int step = 0; step < V; step++) {
        int u = -1, best = INF;
        for (int i = 0; i < V; i++)                 /* 배열 전체에서 최솟값 찾기 */
            if (!done[i] && dist[i] < best) { best = dist[i]; u = i; }
        if (u < 0) break;
        done[u] = 1;
        for (int e = first_edge[u]; e >= 0; e = next_edge[e])
            if (dist[u] + edge_w[e] < dist[edge_to[e]]) {
                dist[edge_to[e]] = dist[u] + edge_w[e];
                prev[edge_to[e]] = u;
            }
    }
}

/* ---------- 최소 힙(08장과 같은 1번부터 시작하는 배열 힙) ---------- */
typedef struct { int key, vertex; } HeapItem;
static HeapItem *heap;
static int heap_size;

static void heap_push(int key, int vertex)
{
    int i = ++heap_size;
    heap[i].key = key; heap[i].vertex = vertex;
    while (i > 1 && heap[i / 2].key > heap[i].key) {
        HeapItem t = heap[i]; heap[i] = heap[i / 2]; heap[i / 2] = t;
        i /= 2;
    }
}

static HeapItem heap_pop(void)
{
    HeapItem top = heap[1];
    heap[1] = heap[heap_size--];
    int i = 1;
    for (;;) {
        int l = 2 * i, r = l + 1, m = i;
        if (l <= heap_size && heap[l].key < heap[m].key) m = l;
        if (r <= heap_size && heap[r].key < heap[m].key) m = r;
        if (m == i) break;
        HeapItem t = heap[i]; heap[i] = heap[m]; heap[m] = t;
        i = m;
    }
    return top;
}

typedef struct { long long pops, stale, edge_checks, settled; } Stats;

static int heuristic_tenths = 10; /* A* 추정값에 곱할 값의 10배(10이면 1배, 15면 1.5배) */

static int manhattan(int a, int b)
{
    int ar = a / side, ac = a % side, br = b / side, bc = b % side;
    return (int)((long long)(abs(ar - br) + abs(ac - bc)) * min_w * heuristic_tenths / 10);
}

/* skip_stale: 확정된 정점을 다시 꺼내면 건너뛸지. target >= 0이고 use_astar면 A* */
static Stats dijkstra_heap(int source, int target, int skip_stale, int use_astar)
{
    Stats s = { 0, 0, 0, 0 };
    for (int i = 0; i < V; i++) { dist[i] = INF; done[i] = 0; prev[i] = -1; }
    heap_size = 0;
    dist[source] = 0;
    heap_push(use_astar ? manhattan(source, target) : 0, source);
    while (heap_size > 0) {
        HeapItem item = heap_pop();
        int u = item.vertex;
        s.pops++;
        if (done[u]) {
            s.stale++;                              /* 예전 거리로 남아 있던 낡은 항목 */
            if (skip_stale) continue;
        } else {
            done[u] = 1;
            s.settled++;
        }
        if (u == target) break;                     /* 목적지가 확정되면 끝 */
        for (int e = first_edge[u]; e >= 0; e = next_edge[e]) {
            s.edge_checks++;
            int v = edge_to[e], nd = dist[u] + edge_w[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(use_astar ? nd + manhattan(v, target) : nd, v);
            }
        }
    }
    return s;
}

/* 경로를 거꾸로 따라가 교차로 목록을 만들고, 도로 시간의 합이 dist와 같은지 확인 */
static int check_path(int source, int target, int print)
{
    static int path[4000000];
    int len = 0;
    for (int v = target; v != -1; v = prev[v]) path[len++] = v;
    if (path[len - 1] != source) return 0;
    long long sum = 0;
    for (int i = len - 1; i > 0; i--) {
        int a = path[i], b = path[i - 1], w = -1;
        for (int e = first_edge[a]; e >= 0; e = next_edge[e]) if (edge_to[e] == b) w = edge_w[e];
        if (w < 0) return 0;                        /* 이웃이 아닌 두 교차로가 이어짐 */
        sum += w;
    }
    if (print) {
        printf("    경로: 교차로 %d개, 앞부분", len);
        for (int i = len - 1; i >= 0 && i >= len - 5; i--) printf(" (%d,%d)", path[i] / side, path[i] % side);
        printf(" ... 끝 (%d,%d)\n", target / side, target % side);
    }
    return sum == dist[target];
}

int main(int argc, char **argv)
{
    side = argc > 1 ? atoi(argv[1]) : 1000;
    int run_array = argc > 2 ? atoi(argv[2]) : 0;
    min_w = argc > 3 ? atoi(argv[3]) : 1;
    if (min_w < 1 || min_w > 100) min_w = 1;
    build_city();
    heap = malloc(sizeof(HeapItem) * (4 * (size_t)V + 2));
    int source = 0, target = V - 1;                 /* 왼쪽 위 → 오른쪽 아래 */

    printf("정점 %d개, 간선(한 방향씩) %d개, 도로 시간 %d~100\n", V, E, min_w);
    printf("  인접 행렬이라면 칸 %.0f개, int 4바이트로 %.1fGB\n",
           (double)V * V, (double)V * V * 4 / 1e9);
    printf("  인접 리스트 메모리: %.1fMB\n", (V * 4.0 + E * 12.0) / 1e6);

    double t = now();
    Stats s = dijkstra_heap(source, -1, 1, 0);
    double t_heap = now() - t;
    int full_dist = dist[target];
    printf("  힙(건너뜀)     %.3f초, 꺼낸 항목 %lld개 중 낡은 항목 %lld개(%.1f%%), 이웃 살핌 %lld번\n",
           t_heap, s.pops, s.stale, 100.0 * s.stale / s.pops, s.edge_checks);
    t = now();
    s = dijkstra_heap(source, -1, 0, 0);
    printf("  힙(안 건너뜀)  %.3f초, 꺼낸 항목 %lld개, 이웃 살핌 %lld번, 거리 같음: %s\n",
           now() - t, s.pops, s.edge_checks, dist[target] == full_dist ? "예" : "아니오");

    t = now();
    Stats sd = dijkstra_heap(source, target, 1, 0);
    double t_d = now() - t;
    printf("  다익스트라(목적지에서 멈춤) %.3f초, 확정한 정점 %lld개, 최단 시간 %d\n",
           t_d, sd.settled, dist[target]);
    printf("    경로 검사: %s\n", check_path(source, target, 1) ? "통과" : "실패");
    t = now();
    Stats sa = dijkstra_heap(source, target, 1, 1);
    double t_a = now() - t;
    printf("  A*(남은 칸 수 x %d)         %.3f초, 확정한 정점 %lld개(다익스트라의 %.1f%%), 최단 시간 %d, 경로 검사: %s\n",
           min_w, t_a, sa.settled, 100.0 * sa.settled / sd.settled, dist[target],
           check_path(source, target, 0) ? "통과" : "실패");

    /* 남은 칸 수에 곱하는 값을 키우면 탐색은 줄지만 최단 경로를 놓칠 수 있습니다. */
    printf("  A* 추정값(남은 칸 수 x %d)에 곱하는 값을 바꿔 보기(출발 → 도착 두 쌍)\n", min_w);
    int pairs[2][2] = { { 0, V - 1 }, { (side / 4) * side + side / 4, (side * 3 / 4) * side + side * 3 / 4 } };
    int scales[9] = { 10, 15, 20, 30, 50, 100, 250, 500, 1000 };
    for (int p = 0; p < 2; p++) {
        heuristic_tenths = 10;
        Stats base = dijkstra_heap(pairs[p][0], pairs[p][1], 1, 0);
        int best = dist[pairs[p][1]];
        printf("    쌍 %d: 다익스트라 확정 %lld개, 최단 시간 %d\n", p + 1, base.settled, best);
        for (int k = 0; k < 9; k++) {
            heuristic_tenths = scales[k];
            Stats a = dijkstra_heap(pairs[p][0], pairs[p][1], 1, 1);
            printf("      x%-5.1f 확정 %8lld개(%5.1f%%), 찾은 시간 %d %s\n", scales[k] / 10.0, a.settled,
                   100.0 * a.settled / base.settled, dist[pairs[p][1]],
                   dist[pairs[p][1]] == best ? "(최단)" : "(최단보다 김)");
        }
    }
    heuristic_tenths = 10;

    if (run_array) {
        t = now();
        dijkstra_array(source);
        printf("  배열 방식      %.3f초, 거리 같음: %s\n", now() - t,
               dist[target] == full_dist ? "예" : "아니오");
    }
    return 0;
}
