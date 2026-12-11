1000×1000 격자(교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드입니다. 요구하신 조건을 모두 반영했습니다.

- 그래프는 인접 리스트로 저장합니다. 노드가 100만 개라 `malloc`으로 잡은 배열 기반 연결 리스트(`head` / `next` / `to` / `w`)를 씁니다.
- 우선순위 큐는 배열로 만든 최소 힙이고, 연산은 **삽입(push)** 과 **최솟값 꺼내기(pop)** 두 가지뿐입니다.
- decrease-key가 없으니 **지연 삭제(lazy deletion)** 방식을 씁니다. 거리가 줄어들 때마다 새 항목을 힙에 그냥 넣고, 꺼낸 항목이 이미 더 짧은 거리로 확정된 노드라면 버립니다.
- `prev` 배열로 도착점에서 출발점까지 거꾸로 따라간 다음, 출발점부터 순서대로 경로를 출력합니다.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)                 /* 교차로 수: 1,000,000 */

/* 양방향 도로이므로 간선 하나당 방향 간선 2개
   가로 도로: ROWS * (COLS - 1), 세로 도로: (ROWS - 1) * COLS */
#define MAX_EDGES (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS))   /* 3,996,000 */

#define INF INT_MAX

/* ---------------- 인접 리스트 ---------------- */
typedef struct {
    int *head;   /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
    int *next;   /* next[e]: 같은 출발 노드의 다음 간선 번호 */
    int *to;     /* to[e]: 간선 e의 도착 노드 */
    int *w;      /* w[e]: 간선 e의 이동 시간 (1~100) */
    int edge_count;
} Graph;

static void *xmalloc(size_t size) {
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "메모리 할당 실패 (%zu bytes)\n", size);
        exit(EXIT_FAILURE);
    }
    return p;
}

static void graph_init(Graph *g) {
    g->head = xmalloc(sizeof(int) * N);
    g->next = xmalloc(sizeof(int) * MAX_EDGES);
    g->to   = xmalloc(sizeof(int) * MAX_EDGES);
    g->w    = xmalloc(sizeof(int) * MAX_EDGES);
    g->edge_count = 0;
    for (int i = 0; i < N; i++) g->head[i] = -1;
}

static void graph_free(Graph *g) {
    free(g->head); free(g->next); free(g->to); free(g->w);
}

static void add_edge(Graph *g, int u, int v, int w) {
    int e = g->edge_count++;
    g->to[e]   = v;
    g->w[e]    = w;
    g->next[e] = g->head[u];
    g->head[u] = e;
}

static int node_id(int r, int c) { return r * COLS + c; }

/* 바둑판 도시 생성: 각 도로에 1~100 사이 이동 시간을 무작위로 부여 */
static void build_grid(Graph *g, unsigned int seed) {
    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = node_id(r, c);
            if (c + 1 < COLS) {                    /* 오른쪽 도로 */
                int v = node_id(r, c + 1);
                int w = rand() % 100 + 1;
                add_edge(g, u, v, w);
                add_edge(g, v, u, w);
            }
            if (r + 1 < ROWS) {                    /* 아래쪽 도로 */
                int v = node_id(r + 1, c);
                int w = rand() % 100 + 1;
                add_edge(g, u, v, w);
                add_edge(g, v, u, w);
            }
        }
    }
}

/* ---------------- 배열 기반 최소 힙 (삽입 / 최솟값 꺼내기만) ---------------- */
typedef struct {
    int dist;
    int node;
} HeapItem;

typedef struct {
    HeapItem *data;
    int size;
    int capacity;
} MinHeap;

static void heap_init(MinHeap *h, int capacity) {
    h->data = xmalloc(sizeof(HeapItem) * capacity);
    h->size = 0;
    h->capacity = capacity;
}

static void heap_free(MinHeap *h) { free(h->data); }

static void heap_push(MinHeap *h, int dist, int node) {
    if (h->size >= h->capacity) {
        fprintf(stderr, "힙 용량 초과\n");
        exit(EXIT_FAILURE);
    }
    int i = h->size++;
    /* 부모보다 작으면 위로 올림 (sift-up) */
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent].dist <= dist) break;
        h->data[i] = h->data[parent];
        i = parent;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

/* 호출 전에 size > 0 인지 확인해야 함 */
static HeapItem heap_pop(MinHeap *h) {
    HeapItem top  = h->data[0];
    HeapItem last = h->data[--h->size];
    int n = h->size;
    int i = 0;

    /* 마지막 원소를 루트 자리에 두고 아래로 내림 (sift-down) */
    while (1) {
        int child = 2 * i + 1;
        if (child >= n) break;
        if (child + 1 < n && h->data[child + 1].dist < h->data[child].dist)
            child++;
        if (last.dist <= h->data[child].dist) break;
        h->data[i] = h->data[child];
        i = child;
    }
    if (n > 0) h->data[i] = last;
    return top;
}

/* ---------------- 다익스트라 ---------------- */
/* src에서 dst까지 최단 거리를 반환. 도달 불가면 INF.
   prev[v]에는 최단 경로에서 v 직전 노드가 저장됨. */
static int dijkstra(const Graph *g, int src, int dst, int *dist, int *prev) {
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    /* decrease-key가 없으므로 같은 노드가 힙에 여러 번 들어갈 수 있다.
       push는 "출발점 1번 + 거리 갱신에 성공한 횟수"만큼 일어나고,
       갱신은 간선 하나당 최대 한 번 일어나므로(간선 u->v는 u가 확정될 때 한 번만 검사)
       힙에 동시에 들어가는 항목 수는 MAX_EDGES + 1을 넘지 않는다. */
    MinHeap h;
    heap_init(&h, MAX_EDGES + 1);

    dist[src] = 0;
    heap_push(&h, 0, src);

    while (h.size > 0) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 지연 삭제: 이미 더 짧은 거리로 확정된 노드의 낡은 항목은 버린다 */
        if (cur.dist > dist[u]) continue;

        /* 도착점이 힙에서 나오는 순간 거리가 확정되므로 바로 종료 */
        if (u == dst) break;

        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            int v  = g->to[e];
            int nd = cur.dist + g->w[e];   /* 최대 100 * 1,000,000 = 1억이라 int로 충분 */
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);
            }
        }
    }

    heap_free(&h);
    return dist[dst];
}

/* ---------------- 경로 복원 및 출력 ---------------- */
static void print_path(const int *prev, int src, int dst) {
    int *path = xmalloc(sizeof(int) * N);
    int len = 0;

    /* 도착점에서 prev를 따라 출발점까지 거꾸로 이동 */
    for (int v = dst; v != -1; v = prev[v]) {
        path[len++] = v;
        if (v == src) break;
    }

    if (path[len - 1] != src) {
        printf("경로가 없습니다.\n");
        free(path);
        return;
    }

    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");
    /* 거꾸로 모았으므로 뒤에서부터 출력하면 출발점 -> 도착점 순서 */
    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)%s", r, c, (i > 0) ? " -> " : "\n");
        if ((len - 1 - i) % 10 == 9 && i > 0) printf("\n");   /* 10개마다 줄바꿈 */
    }

    free(path);
}

int main(int argc, char *argv[]) {
    /* 사용법: ./dijkstra [출발행 출발열 도착행 도착열 [시드]] */
    int sr = 0, sc = 0, er = ROWS - 1, ec = COLS - 1;
    unsigned int seed = 12345;

    if (argc >= 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        er = atoi(argv[3]); ec = atoi(argv[4]);
    }
    if (argc >= 6) seed = (unsigned int)strtoul(argv[5], NULL, 10);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        er < 0 || er >= ROWS || ec < 0 || ec >= COLS) {
        fprintf(stderr, "좌표는 0 ~ %d 범위여야 합니다.\n", ROWS - 1);
        return EXIT_FAILURE;
    }

    Graph g;
    graph_init(&g);
    build_grid(&g, seed);

    int *dist = xmalloc(sizeof(int) * N);
    int *prev = xmalloc(sizeof(int) * N);

    int src = node_id(sr, sc);
    int dst = node_id(er, ec);

    int d = dijkstra(&g, src, dst, dist, prev);

    if (d == INF) {
        printf("(%d, %d)에서 (%d, %d)로 가는 경로가 없습니다.\n", sr, sc, er, ec);
    } else {
        printf("(%d, %d) -> (%d, %d) 최단 이동 시간: %d\n", sr, sc, er, ec, d);
        print_path(prev, src, dst);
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
./dijkstra                      # (0,0) -> (999,999), 시드 12345
./dijkstra 10 20 900 750 777    # 출발 (10,20), 도착 (900,750), 시드 777
```

## 설계하면서 신경 쓴 부분

**1. 힙 크기는 노드 수(N)가 아니라 간선 수 기준으로 잡아야 합니다**

decrease-key가 있는 힙이라면 노드 하나당 항목이 하나뿐이라 용량이 N이면 충분합니다. 하지만 지금처럼 삽입만 있으면 같은 교차로가 거리가 갱신될 때마다 힙에 또 들어갑니다. 그래서 힙에 쌓일 수 있는 최대 개수는 "거리 갱신 횟수 + 1"이고, 각 방향 간선은 출발 노드가 확정될 때 한 번만 검사되므로 이 값은 방향 간선 수(약 400만) + 1을 넘지 않습니다. 용량을 N(100만)으로 잡으면 운이 나쁜 입력에서 넘칠 수 있으니 `MAX_EDGES + 1`로 잡았습니다. 항목 하나가 8바이트라 약 32MB입니다.

**2. 낡은 항목 거르기 (`if (cur.dist > dist[u]) continue;`)**

이 한 줄이 decrease-key를 대신합니다. 힙에서 꺼낸 거리가 현재 `dist[u]`보다 크다면, 그 사이에 더 짧은 경로로 이미 처리된 노드라는 뜻이므로 건너뜁니다. 거리 갱신은 `nd < dist[v]`처럼 엄격하게 작을 때만 하므로, 같은 거리의 항목이 중복으로 들어가 한 노드를 두 번 처리하는 일도 없습니다.

**3. 메모리는 모두 힙 영역(malloc)에**

100만 개짜리 배열을 지역 변수로 선언하면 스택 오버플로가 납니다. 그래프(약 52MB), 우선순위 큐(약 32MB), `dist`/`prev`(각 4MB), 경로 배열(4MB)을 모두 `malloc`으로 잡았습니다. 합쳐서 100MB 안팎입니다.

**4. 오버플로 걱정은 없습니다**

경로가 아무리 길어도 교차로 100만 개 × 최대 100이라 1억을 넘지 않으므로 `int`로 충분합니다. 가중치 범위를 크게 늘린다면 `long long`으로 바꾸시면 됩니다.

**5. 도착점이 꺼내지면 바로 종료**

다익스트라에서는 노드가 힙에서 (낡지 않은 항목으로) 나오는 순간 그 거리가 확정됩니다. 그래서 도착점이 나오면 나머지 탐색을 하지 않고 끝냅니다. 도착점이 가까우면 전체 100만 개를 다 보지 않아도 됩니다.

**6. 경로 복원**

`prev[v]`에 "v에 오기 직전 교차로"를 기록해 두고, 도착점에서 `prev`를 따라가며 배열에 담습니다. 이렇게 모은 순서는 도착점→출발점이므로 배열을 뒤에서부터 출력해 출발점→도착점 순서로 보여 줍니다.

## 시간 복잡도

힙 연산이 최대 O(E)번 일어나고 각각 O(log E)이므로 전체 O(E log E)입니다. E가 약 400만이라 `-O2`로 컴파일하면 보통 1초 안팎에 끝나는 규모입니다. log E는 log V의 두 배 이내라 decrease-key 방식과 비교해도 실제 성능 차이는 크지 않고, 구현은 훨씬 단순합니다.

## 바꿔 쓰실 때 참고

- 도로 이동 시간을 파일에서 읽고 싶으시면 `build_grid` 안에서 `rand() % 100 + 1` 대신 입력값을 넣으시면 됩니다. 나머지 코드는 그대로 쓰면 됩니다.
- 일방통행 도로가 있다면 `add_edge`를 한 방향만 호출하시면 됩니다. 이때도 `MAX_EDGES`는 상한이므로 그대로 둬도 됩니다.
- 경로가 수천 개 교차로로 길어질 수 있어서 출력이 많습니다. 필요하면 `print_path`에서 교차로 수와 처음/끝 몇 개만 출력하도록 줄이셔도 됩니다.
