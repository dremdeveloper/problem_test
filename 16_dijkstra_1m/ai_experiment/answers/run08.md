1000×1000 격자(정점 100만 개, 간선 약 400만 개)에서 돌아가는 다익스트라 코드입니다. 요청하신 조건에 맞춰 이렇게 구성했습니다.

- **그래프**: 인접 리스트로 저장합니다. 정점이 100만 개라 정점마다 `malloc`으로 노드를 만들면 느리고 메모리도 낭비되니까, 배열 기반 연결 리스트(`head` / `next` / `to` / `w`)로 구현했습니다. 구조는 인접 리스트 그대로이고, 노드를 미리 잡아 둔 배열에서 꺼내 쓰는 방식입니다.
- **우선순위 큐**: 배열로 만든 최소 힙이고 연산은 `heap_push`(삽입)와 `heap_pop`(최솟값 꺼내기) 두 개뿐입니다.
- **decrease-key가 없는 문제 해결**: 거리가 갱신될 때마다 `(새 거리, 정점)`을 힙에 **새로 넣고**, 꺼냈을 때 그 거리가 `dist[정점]`보다 크면 이미 낡은 항목이므로 건너뜁니다(lazy deletion). 이렇게 하면 힙에 같은 정점이 여러 번 들어갈 수 있으므로 힙 크기를 정점 수가 아니라 **간선 수 + 1**로 잡아야 합니다.
- **경로 복원**: `prev[v]`에 "v로 오기 직전 교차로"를 기록해 두고, 도착점에서 출발점까지 거꾸로 따라간 뒤 뒤집어서 출력합니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>

#define ROWS 1000
#define COLS 1000
#define V    (ROWS * COLS)                                   /* 교차로 수: 1,000,000 */
#define ROADS ((ROWS) * (COLS - 1) + (ROWS - 1) * (COLS))    /* 도로 수(무방향) */
#define E    (2 * ROADS)                                     /* 방향 간선 수: 약 400만 */
#define INF  INT_MAX

/* ---------------- 인접 리스트 (배열 기반) ---------------- */
typedef struct {
    int *head;      /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
    int *next;      /* next[e]: 같은 정점에서 나가는 다음 간선 번호 */
    int *to;        /* to[e]  : 간선 e의 도착 정점 */
    int *w;         /* w[e]   : 간선 e의 이동 시간 */
    int  edge_count;
} Graph;

static int graph_init(Graph *g, int vcount, int ecap)
{
    g->head = malloc(sizeof(int) * vcount);
    g->next = malloc(sizeof(int) * ecap);
    g->to   = malloc(sizeof(int) * ecap);
    g->w    = malloc(sizeof(int) * ecap);
    if (!g->head || !g->next || !g->to || !g->w) return 0;

    for (int i = 0; i < vcount; i++) g->head[i] = -1;
    g->edge_count = 0;
    return 1;
}

static void graph_free(Graph *g)
{
    free(g->head); free(g->next); free(g->to); free(g->w);
}

static void add_edge(Graph *g, int u, int v, int w)
{
    int e = g->edge_count++;
    g->to[e]   = v;
    g->w[e]    = w;
    g->next[e] = g->head[u];
    g->head[u] = e;
}

/* 도로는 양방향이므로 간선 두 개를 넣는다 */
static void add_road(Graph *g, int u, int v, int w)
{
    add_edge(g, u, v, w);
    add_edge(g, v, u, w);
}

/* ---------------- 배열 기반 최소 힙 (삽입 / 최솟값 꺼내기만) ---------------- */
typedef struct {
    int dist;   /* 우선순위: 출발점부터의 거리 */
    int node;   /* 교차로 번호 */
} HeapItem;

typedef struct {
    HeapItem *data;
    int size;
    int capacity;
} MinHeap;

static int heap_init(MinHeap *h, int capacity)
{
    h->data = malloc(sizeof(HeapItem) * capacity);
    h->size = 0;
    h->capacity = capacity;
    return h->data != NULL;
}

static void heap_free(MinHeap *h) { free(h->data); }

/* 삽입: 맨 끝에 넣고 부모보다 작으면 위로 올린다 (sift-up) */
static void heap_push(MinHeap *h, int dist, int node)
{
    if (h->size >= h->capacity) {
        fprintf(stderr, "heap overflow\n");
        exit(1);
    }
    int i = h->size++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->data[p].dist <= dist) break;
        h->data[i] = h->data[p];        /* 부모를 아래로 내림 */
        i = p;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

/* 최솟값 꺼내기: 루트를 꺼내고, 마지막 원소를 루트 자리에서 아래로 내린다 (sift-down)
   호출하기 전에 size > 0 인지 확인해야 한다 */
static HeapItem heap_pop(MinHeap *h)
{
    HeapItem top  = h->data[0];
    HeapItem last = h->data[--h->size];
    int i = 0;

    while (1) {
        int l = 2 * i + 1;
        if (l >= h->size) break;
        int c = l;
        if (l + 1 < h->size && h->data[l + 1].dist < h->data[l].dist)
            c = l + 1;                  /* 두 자식 중 작은 쪽 */
        if (h->data[c].dist >= last.dist) break;
        h->data[i] = h->data[c];        /* 자식을 위로 올림 */
        i = c;
    }
    h->data[i] = last;
    return top;
}

/* ---------------- 다익스트라 ---------------- */
/* 반환값: start에서 goal까지의 최단 거리, 도달 불가면 INF */
static int dijkstra(const Graph *g, int start, int goal, int *dist, int *prev)
{
    MinHeap h;
    /* decrease-key가 없어서 같은 정점이 여러 번 들어갈 수 있다.
       각 정점은 한 번만 확정되고 그때 나가는 간선을 한 번씩만 보므로,
       삽입 횟수는 최대 (간선 수 + 1)이다. */
    if (!heap_init(&h, g->edge_count + 1)) {
        fprintf(stderr, "heap alloc failed\n");
        exit(1);
    }

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[start] = 0;
    heap_push(&h, 0, start);

    while (h.size > 0) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 낡은 항목: 이미 더 짧은 거리로 확정된 정점이면 건너뛴다 */
        if (cur.dist > dist[u]) continue;

        /* 도착점이 힙에서 꺼내지는 순간 최단 거리가 확정되므로 바로 끝낸다 */
        if (u == goal) break;

        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            int v  = g->to[e];
            int nd = dist[u] + g->w[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);   /* 갱신된 거리로 새로 삽입 */
            }
        }
    }

    heap_free(&h);
    return dist[goal];
}

/* ---------------- 경로 출력 ---------------- */
static void print_path(const int *prev, int start, int goal)
{
    int *path = malloc(sizeof(int) * V);
    if (!path) { fprintf(stderr, "path alloc failed\n"); exit(1); }

    /* 도착점에서 prev를 따라 출발점까지 거꾸로 간다 */
    int len = 0;
    for (int v = goal; v != -1; v = prev[v]) {
        path[len++] = v;
        if (v == start) break;
    }

    printf("지나는 교차로 수: %d\n", len);
    /* 거꾸로 모았으므로 뒤에서부터 출력하면 출발 -> 도착 순서가 된다 */
    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d,%d)", r, c);
        if (i > 0) printf(" -> ");
        if ((len - i) % 8 == 0) printf("\n");   /* 8개마다 줄바꿈 */
    }
    printf("\n");
    free(path);
}

/* ---------------- main ---------------- */
int main(int argc, char *argv[])
{
    /* 사용법: ./dijkstra [출발행 출발열 도착행 도착열 [seed]] */
    int sr = 0, sc = 0, tr = ROWS - 1, tc = COLS - 1;
    unsigned seed = 42;
    if (argc >= 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        tr = atoi(argv[3]); tc = atoi(argv[4]);
    }
    if (argc >= 6) seed = (unsigned)atoi(argv[5]);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        tr < 0 || tr >= ROWS || tc < 0 || tc >= COLS) {
        fprintf(stderr, "좌표 범위는 0~%d, 0~%d 입니다.\n", ROWS - 1, COLS - 1);
        return 1;
    }

    Graph g;
    if (!graph_init(&g, V, E)) {
        fprintf(stderr, "graph alloc failed\n");
        return 1;
    }

    /* 바둑판 도로 만들기: 오른쪽, 아래쪽 이웃과 연결 (이동 시간 1~100) */
    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int id = r * COLS + c;
            if (c + 1 < COLS) add_road(&g, id, id + 1,    rand() % 100 + 1);
            if (r + 1 < ROWS) add_road(&g, id, id + COLS, rand() % 100 + 1);
        }
    }

    int *dist = malloc(sizeof(int) * V);
    int *prev = malloc(sizeof(int) * V);
    if (!dist || !prev) {
        fprintf(stderr, "alloc failed\n");
        return 1;
    }

    int start = sr * COLS + sc;
    int goal  = tr * COLS + tc;

    clock_t t0 = clock();
    int d = dijkstra(&g, start, goal, dist, prev);
    clock_t t1 = clock();

    if (d == INF) {
        printf("(%d,%d)에서 (%d,%d)로 가는 경로가 없습니다.\n", sr, sc, tr, tc);
    } else {
        printf("(%d,%d) -> (%d,%d) 최단 이동 시간: %d\n", sr, sc, tr, tc, d);
        printf("탐색 시간: %.3f초\n", (double)(t1 - t0) / CLOCKS_PER_SEC);
        print_path(prev, start, goal);
    }

    free(dist);
    free(prev);
    graph_free(&g);
    return 0;
}
```

## 컴파일과 실행

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                       # (0,0) -> (999,999), seed 42
./dijkstra 10 20 900 750 7       # (10,20) -> (900,750), seed 7
```

## 짚고 넘어갈 점

1. **힙 크기를 정점 수(100만)로 잡으면 안 됩니다.** decrease-key가 없으니 한 정점이 거리가 갱신될 때마다 다시 들어갑니다. 각 정점은 힙에서 "유효하게" 한 번만 처리되고 그때 나가는 간선마다 최대 한 번 삽입하므로, 삽입 총횟수는 `방향 간선 수 + 1`(약 400만)을 넘지 않습니다. 그래서 `capacity = edge_count + 1`로 잡았습니다.

2. **`if (cur.dist > dist[u]) continue;`가 핵심입니다.** 이 줄이 없으면 낡은 항목을 꺼낼 때마다 이웃을 다시 훑게 되어 결과는 맞더라도 시간이 크게 늘어납니다. 별도 `visited` 배열을 써도 같은 효과입니다.

3. **큰 배열은 전부 `malloc`으로 잡았습니다.** `int dist[1000000];` 같은 배열을 함수 안 지역 변수로 선언하면 스택 크기(보통 1~8MB)를 넘어 바로 세그멘테이션 폴트가 납니다.

4. **메모리 사용량**은 대략 이렇습니다.
   - 인접 리스트: `head` 4MB + `next`/`to`/`w` 각 16MB = 약 52MB
   - `dist`, `prev`: 각 4MB
   - 힙: 400만 × 8바이트 = 약 32MB
   - 합계 약 100MB 정도입니다. 메모리가 빠듯하면 `w`를 `unsigned char`로 바꾸면(이동 시간이 1~100이라 1바이트로 충분) 12MB를 줄일 수 있습니다.

5. **오버플로**: 최단 경로에 들어가는 간선은 많아야 수천 개 수준이고 간선당 최대 100이라 거리 값은 `int` 범위 안에 넉넉히 들어갑니다. `dist[u]`는 힙에서 꺼낼 때 항상 유한한 값이라 `dist[u] + w`에서 `INT_MAX`를 더하는 일도 없습니다.

6. **시간 복잡도**는 O(E log E)이고, E ≈ 400만이면 log E ≈ 22라 `-O2`로 컴파일했을 때 보통 1초 안팎에서 끝납니다. 도착점이 꺼내지는 순간 바로 멈추기 때문에 출발점과 도착점이 가까우면 훨씬 빨리 끝납니다.

7. **실제 도로 데이터를 쓰려면** `main`의 `rand() % 100 + 1` 부분만 파일에서 읽은 값으로 바꾸면 됩니다. 예를 들어 가로 도로 1000×999개, 세로 도로 999×1000개의 이동 시간을 순서대로 담은 파일을 `fscanf`로 읽어 `add_road`에 넘기면 됩니다.
