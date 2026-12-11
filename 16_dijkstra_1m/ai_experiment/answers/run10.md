좋은 주제네요. 조건을 정리하면 다음과 같습니다.

- 정점 100만 개(1000 × 1000 격자), 도로는 상하좌우 이웃끼리 양방향
- 간선 가중치 1~100
- 인접 리스트로 저장
- 다익스트라, 우선순위 큐는 배열 기반 최소 힙을 직접 구현
- 힙에는 **삽입(push)과 최솟값 꺼내기(pop)만** 있고 decrease-key는 없음
- 도착점에서 `prev` 배열을 거꾸로 따라가 경로 출력

decrease-key가 없으니 **지연 삭제(lazy deletion)** 방식으로 처리합니다. 거리가 더 짧아질 때마다 `(새 거리, 정점)`을 힙에 그냥 새로 넣고, 꺼냈을 때 `dist[node]`보다 큰 값이면 이미 더 좋은 값으로 처리된 "낡은 항목"이므로 버리는 방식입니다.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)
#define INF  INT_MAX

/* ---------------- 인접 리스트 (배열 기반 연결 리스트) ---------------- */
/* 정점마다 malloc을 하면 100만 번 할당이 일어나므로,
   간선을 하나의 큰 배열에 넣고 head/next 인덱스로 연결합니다. */
typedef struct {
    int to;     /* 도착 정점 */
    int w;      /* 이동 시간 */
    int next;   /* 같은 출발 정점의 다음 간선 인덱스 (-1이면 끝) */
} Edge;

static int  *head;
static Edge *edges;
static int   edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    edges[edge_cnt].to   = v;
    edges[edge_cnt].w    = w;
    edges[edge_cnt].next = head[u];
    head[u] = edge_cnt++;
}

/* 양방향 도로: 같은 이동 시간으로 두 방향 간선을 추가 */
static void add_road(int u, int v, int w)
{
    add_edge(u, v, w);
    add_edge(v, u, w);
}

static int id(int r, int c) { return r * COLS + c; }

/* ---------------- 배열 기반 최소 힙 (push / pop만) ---------------- */
typedef struct {
    int dist;
    int node;
} HeapItem;

typedef struct {
    HeapItem *data;
    int size;
    int cap;
} MinHeap;

static void heap_init(MinHeap *h, int cap)
{
    h->data = (HeapItem *)malloc(sizeof(HeapItem) * cap);
    if (!h->data) { fprintf(stderr, "heap malloc failed\n"); exit(1); }
    h->size = 0;
    h->cap  = cap;
}

static void heap_free(MinHeap *h)
{
    free(h->data);
    h->data = NULL;
    h->size = h->cap = 0;
}

static void heap_swap(HeapItem *a, HeapItem *b)
{
    HeapItem t = *a; *a = *b; *b = t;
}

static void heap_push(MinHeap *h, int dist, int node)
{
    if (h->size == h->cap) {               /* 꽉 차면 두 배로 늘림 */
        int new_cap = h->cap * 2;
        HeapItem *p = (HeapItem *)realloc(h->data, sizeof(HeapItem) * new_cap);
        if (!p) { fprintf(stderr, "heap realloc failed\n"); exit(1); }
        h->data = p;
        h->cap  = new_cap;
    }

    int i = h->size++;
    h->data[i].dist = dist;
    h->data[i].node = node;

    /* sift-up */
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent].dist <= h->data[i].dist) break;
        heap_swap(&h->data[parent], &h->data[i]);
        i = parent;
    }
}

/* 비어 있지 않을 때만 호출 */
static HeapItem heap_pop(MinHeap *h)
{
    HeapItem top = h->data[0];
    h->data[0] = h->data[--h->size];

    /* sift-down */
    int i = 0;
    for (;;) {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        int smallest = i;

        if (l < h->size && h->data[l].dist < h->data[smallest].dist) smallest = l;
        if (r < h->size && h->data[r].dist < h->data[smallest].dist) smallest = r;
        if (smallest == i) break;

        heap_swap(&h->data[i], &h->data[smallest]);
        i = smallest;
    }
    return top;
}

/* ---------------- 그래프 생성 ---------------- */
static void build_grid(void)
{
    /* 도로 수: 가로 ROWS*(COLS-1) + 세로 (ROWS-1)*COLS = 1,998,000
       양방향이므로 간선은 그 두 배인 3,996,000개 */
    long long roads = (long long)ROWS * (COLS - 1) + (long long)(ROWS - 1) * COLS;
    long long max_edges = roads * 2;

    head  = (int *)malloc(sizeof(int) * N);
    edges = (Edge *)malloc(sizeof(Edge) * max_edges);
    if (!head || !edges) { fprintf(stderr, "graph malloc failed\n"); exit(1); }

    for (int i = 0; i < N; i++) head[i] = -1;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = id(r, c);
            if (c + 1 < COLS) add_road(u, id(r, c + 1), rand() % 100 + 1); /* 오른쪽 */
            if (r + 1 < ROWS) add_road(u, id(r + 1, c), rand() % 100 + 1); /* 아래쪽 */
        }
    }
}

/* ---------------- 다익스트라 ---------------- */
/* dist[], prev[]를 채우고, 도착점에 도달하면 바로 멈춘다 */
static void dijkstra(int src, int dst, int *dist, int *prev)
{
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    MinHeap h;
    heap_init(&h, 1 << 20);   /* 약 100만 칸으로 시작, 부족하면 자동 확장 */

    dist[src] = 0;
    heap_push(&h, 0, src);

    while (h.size > 0) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 지연 삭제: 이미 더 짧은 거리로 확정된 정점의 낡은 항목이면 건너뜀 */
        if (cur.dist > dist[u]) continue;

        /* 목적지를 꺼낸 순간 최단 거리가 확정되므로 종료 */
        if (u == dst) break;

        for (int e = head[u]; e != -1; e = edges[e].next) {
            int v  = edges[e].to;
            int nd = dist[u] + edges[e].w;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);   /* decrease-key 대신 새로 삽입 */
            }
        }
    }

    heap_free(&h);
}

/* ---------------- 경로 출력 ---------------- */
static void print_path(int src, int dst, const int *dist, const int *prev)
{
    if (dist[dst] == INF) {
        printf("경로가 없습니다.\n");
        return;
    }

    /* 도착점에서 prev를 따라 거꾸로 모은 뒤, 뒤집어서 출력 */
    int *path = (int *)malloc(sizeof(int) * N);
    if (!path) { fprintf(stderr, "path malloc failed\n"); exit(1); }

    int len = 0;
    for (int v = dst; v != -1; v = prev[v]) {
        path[len++] = v;
        if (v == src) break;
    }

    printf("최단 이동 시간: %d\n", dist[dst]);
    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");

    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)", r, c);
        if (i > 0) printf(" -> ");
        if ((len - 1 - i) % 8 == 7) printf("\n");  /* 한 줄에 8개씩 */
    }
    printf("\n");

    free(path);
}

/* ---------------- main ---------------- */
int main(int argc, char *argv[])
{
    int sr = 0, sc = 0;                 /* 출발 (행, 열) */
    int tr = ROWS - 1, tc = COLS - 1;   /* 도착 (행, 열) */
    unsigned seed = (unsigned)time(NULL);

    /* 사용법: ./a.out [sr sc tr tc [seed]] */
    if (argc >= 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        tr = atoi(argv[3]); tc = atoi(argv[4]);
    }
    if (argc >= 6) seed = (unsigned)strtoul(argv[5], NULL, 10);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        tr < 0 || tr >= ROWS || tc < 0 || tc >= COLS) {
        fprintf(stderr, "좌표 범위를 벗어났습니다 (0 ~ %d)\n", ROWS - 1);
        return 1;
    }

    srand(seed);
    build_grid();

    /* 100만 개짜리 배열은 스택에 두면 터질 수 있으므로 힙 메모리에 할당 */
    int *dist = (int *)malloc(sizeof(int) * N);
    int *prev = (int *)malloc(sizeof(int) * N);
    if (!dist || !prev) { fprintf(stderr, "malloc failed\n"); return 1; }

    int src = id(sr, sc);
    int dst = id(tr, tc);

    clock_t t0 = clock();
    dijkstra(src, dst, dist, prev);
    clock_t t1 = clock();

    printf("seed = %u, 출발 (%d, %d), 도착 (%d, %d)\n", seed, sr, sc, tr, tc);
    print_path(src, dst, dist, prev);
    printf("다익스트라 수행 시간: %.3f초\n", (double)(t1 - t0) / CLOCKS_PER_SEC);

    free(dist);
    free(prev);
    free(head);
    free(edges);
    return 0;
}
```

컴파일과 실행 예시:

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                      # (0,0) -> (999,999), 시드는 현재 시간
./dijkstra 0 0 999 999 42       # 시드를 고정해서 같은 결과 재현
./dijkstra 10 20 500 700 42     # 출발/도착 지정
```

## 설계 포인트

**1. decrease-key 없이 다익스트라 돌리기 (지연 삭제)**

보통 교과서의 다익스트라는 "힙 안에 있는 정점의 우선순위를 낮춘다"는 연산을 쓰는데, 배열 힙에서 그걸 하려면 각 정점이 힙의 몇 번째 칸에 있는지 위치 배열을 따로 관리해야 합니다. 여기서는 그 대신 같은 정점을 여러 번 넣어도 괜찮다고 보고, 꺼낼 때 걸러냅니다.

```c
if (cur.dist > dist[u]) continue;
```

예를 들어 정점 5가 처음에 거리 80으로 힙에 들어갔다가, 나중에 거리 50으로 다시 들어갔다고 해 봅시다. 힙에서는 50짜리가 먼저 나와 정점 5를 처리하고, 나중에 80짜리가 나오면 `80 > dist[5] = 50`이므로 그냥 버립니다. 결과는 decrease-key 방식과 같고, 코드가 훨씬 간단해집니다.

**2. 힙 크기**

지연 삭제를 쓰면 힙에 들어가는 항목 수가 정점 수(100만)가 아니라 최대 "거리 갱신 횟수"만큼 됩니다. 갱신은 간선 하나당 최대 한 번이라 최악의 경우 간선 수(약 400만)까지 갈 수 있습니다. 그래서 처음엔 약 100만 칸으로 잡고 꽉 차면 `realloc`으로 두 배씩 늘리도록 했습니다. 처음부터 간선 수만큼 잡아도 됩니다(항목당 8바이트라 약 32MB).

**3. 인접 리스트를 배열 하나로**

정점마다 `malloc`으로 노드를 붙이는 연결 리스트를 쓰면 할당이 수백만 번 일어나 느리고 메모리도 흩어집니다. 그래서 간선을 큰 배열 `edges` 하나에 차례로 넣고, `head[u]`(정점 u의 첫 간선)와 `next`(다음 간선) 인덱스로 연결하는 방식을 썼습니다. 형태는 연결 리스트지만 메모리는 한 번만 할당합니다.

**4. 메모리 사용량 (대략)**

| 항목 | 크기 |
|---|---|
| `edges` (약 400만 × 12바이트) | 약 48MB |
| `head`, `dist`, `prev` (각 100만 × 4바이트) | 약 12MB |
| 힙 (최대 400만 × 8바이트) | 최대 약 32MB |

100만 크기 배열을 `int dist[1000000];`처럼 함수 안 지역 변수로 선언하면 스택 오버플로가 날 수 있어서 모두 `malloc`으로 잡았습니다.

**5. 거리 자료형**

가장 먼 두 점이라도 ㄱ자로 돌아가는 경로 하나가 1,998칸이고 칸당 최대 100이니, 최단 거리는 199,800을 넘지 않습니다. 그래서 `int`로 충분하고 오버플로 걱정은 없습니다.

**6. 일찍 멈추기**

두 교차로 사이 경로만 필요하므로, 도착점을 힙에서 꺼낸 순간(그때 최단 거리가 확정됨) 바로 종료합니다. 도착점이 가까우면 100만 개를 다 보지 않고 끝납니다.

**7. 시간 복잡도**

간선 수를 E(약 400만)라고 하면 힙 연산이 최대 E번이므로 O(E log E)입니다. log E는 22 정도라, `-O2`로 컴파일하면 일반적인 PC에서 1초 안팎이면 끝날 규모입니다.

## 응용

- 실제 도로 데이터를 파일로 읽어야 한다면 `build_grid()`만 바꾸면 됩니다. 예를 들어 `u v w` 형식으로 한 줄씩 읽어 `add_road(u, v, w)`를 호출하면 됩니다.
- 일방통행이 섞여 있다면 `add_road` 대신 `add_edge`를 한 방향으로만 호출하면 됩니다.
- 경로 출력이 너무 길면(최대 수천 개 교차로) 앞뒤 몇 개만 출력하거나 파일로 저장하도록 `print_path`를 바꾸면 됩니다.
