1000×1000 격자 도시(교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드를 아래에 정리했습니다. 우선순위 큐에 decrease-key가 없다는 조건이 이 문제의 핵심이라, 그 부분부터 설명하겠습니다.

## 핵심 아이디어: decrease-key 없이 다익스트라 돌리기 (lazy deletion)

힙에 "특정 원소의 우선순위 낮추기"가 없으면, 어떤 교차로의 거리가 더 짧게 갱신될 때 힙 안의 기존 원소를 고칠 수 없습니다. 그래서 흔히 쓰는 방법은 이렇습니다.

1. 거리가 갱신될 때마다 `(새 거리, 교차로)` 쌍을 힙에 **새로 넣습니다**. 예전 항목은 힙에 그대로 남겨 둡니다.
2. 힙에서 꺼낸 항목의 거리가 현재 `dist[u]`보다 크면, 이미 더 짧은 거리로 처리된 낡은(stale) 항목이므로 **그냥 버립니다**.

예를 들어 교차로 7에 대해 `(50, 7)`이 들어간 뒤 더 짧은 길이 발견되어 `(30, 7)`이 또 들어갔다고 해 보겠습니다. `(30, 7)`이 먼저 꺼내져 처리되고, 나중에 `(50, 7)`이 꺼내지면 `50 > dist[7] = 30`이므로 무시합니다. 이 검사 한 줄을 빼면 결과는 맞더라도 같은 교차로를 여러 번 처리하게 되어 느려집니다.

### 힙 크기는 얼마나 잡아야 하나

힙에는 "거리 갱신이 성공할 때마다" 항목이 하나씩 들어갑니다. 각 교차로는 낡지 않은 항목으로 꺼내지는 일이 딱 한 번뿐이고, 그때 나가는 간선을 한 번씩 검사하므로, 갱신 횟수는 방향 간선 수를 넘지 않습니다. 따라서 힙 용량은 **방향 간선 수 + 1**이면 충분합니다.

- 가로 도로: 1000 × 999 = 999,000개
- 세로 도로: 999 × 1000 = 999,000개
- 양방향이므로 인접 리스트에 들어가는 방향 간선은 1,998,000 × 2 = **3,996,000개**

교차로 수(100만)만큼만 힙을 잡으면 넘칠 수 있으니 주의해야 합니다.

### 메모리

데이터가 커서 전부 `malloc`으로 힙 메모리에 잡습니다. 지역 배열로 잡으면 스택 오버플로가 납니다.

- 간선 배열: 약 400만 × 12바이트 ≈ 48MB
- 우선순위 큐: 약 400만 × 8바이트 ≈ 32MB
- `head`, `dist`, `prev`, 경로 배열: 각 4MB

합쳐서 100MB 남짓이라 일반 PC에서는 문제없습니다.

### 거리 자료형

이동 시간이 최대 100이고 경로가 아무리 길어도 교차로 100만 개를 넘지 않으므로 최댓값은 약 1억입니다. `int`(약 21억) 범위 안이라 `int`로 충분합니다.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define V (ROWS * COLS)                                  /* 교차로 수: 1,000,000 */
#define UNDIRECTED_EDGES (ROWS * (COLS - 1) + (ROWS - 1) * COLS)
#define E (UNDIRECTED_EDGES * 2)                         /* 방향 간선 수: 3,996,000 */
#define INF INT_MAX

/* ---------- 인접 리스트 (배열 기반 연결 리스트) ---------- */
typedef struct {
    int to;     /* 도착 교차로 */
    int w;      /* 이동 시간 (1~100) */
    int next;   /* 같은 출발 교차로의 다음 간선 인덱스, 없으면 -1 */
} Edge;

static int  *head;      /* head[u]: u에서 나가는 첫 간선 인덱스 */
static Edge *edges;
static int   edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    edges[edge_cnt].to   = v;
    edges[edge_cnt].w    = w;
    edges[edge_cnt].next = head[u];
    head[u] = edge_cnt++;
}

static void add_road(int u, int v, int w)   /* 양방향 도로 */
{
    add_edge(u, v, w);
    add_edge(v, u, w);
}

static int id_of(int r, int c) { return r * COLS + c; }

/* ---------- 배열 기반 최소 힙 (삽입, 최솟값 꺼내기만 지원) ---------- */
typedef struct {
    int dist;
    int node;
} HeapItem;

typedef struct {
    HeapItem *data;
    int size;
    int cap;
} MinHeap;

static int heap_init(MinHeap *h, int cap)
{
    h->data = (HeapItem *)malloc(sizeof(HeapItem) * (size_t)cap);
    h->size = 0;
    h->cap  = cap;
    return h->data != NULL;
}

static void heap_free(MinHeap *h) { free(h->data); }

static void heap_push(MinHeap *h, int dist, int node)
{
    if (h->size == h->cap) {          /* 이론상 오지 않지만 안전장치 */
        fprintf(stderr, "heap overflow\n");
        exit(1);
    }

    int i = h->size++;
    /* 부모보다 작으면 위로 올리기 (sift-up) */
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent].dist <= dist) break;
        h->data[i] = h->data[parent];
        i = parent;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

static HeapItem heap_pop(MinHeap *h)   /* 호출 전 size > 0 이어야 함 */
{
    HeapItem top  = h->data[0];
    HeapItem last = h->data[--h->size];

    int i = 0;
    /* 마지막 원소를 루트에 두고 아래로 내리기 (sift-down) */
    while (1) {
        int left  = 2 * i + 1;
        int right = left + 1;
        int child;

        if (left >= h->size) break;
        child = left;
        if (right < h->size && h->data[right].dist < h->data[left].dist)
            child = right;
        if (last.dist <= h->data[child].dist) break;

        h->data[i] = h->data[child];
        i = child;
    }
    if (h->size > 0) h->data[i] = last;

    return top;
}

/* ---------- 다익스트라 (lazy deletion) ---------- */
static void dijkstra(int src, int dst, int *dist, int *prev)
{
    MinHeap pq;
    if (!heap_init(&pq, E + 1)) {
        fprintf(stderr, "heap alloc failed\n");
        exit(1);
    }

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    dist[src] = 0;
    heap_push(&pq, 0, src);

    while (pq.size > 0) {
        HeapItem cur = heap_pop(&pq);
        int u = cur.node;

        /* 이미 더 짧은 거리로 처리된 낡은 항목이면 버린다 */
        if (cur.dist > dist[u]) continue;

        /* 목적지가 확정되면 더 볼 필요 없음 */
        if (u == dst) break;

        for (int e = head[u]; e != -1; e = edges[e].next) {
            int v  = edges[e].to;
            int nd = dist[u] + edges[e].w;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&pq, nd, v);   /* decrease-key 대신 새로 삽입 */
            }
        }
    }

    heap_free(&pq);
}

/* ---------- 경로 출력 ---------- */
static void print_path(int src, int dst, const int *dist, const int *prev)
{
    if (dist[dst] == INF) {
        printf("경로가 없습니다.\n");
        return;
    }

    int *path = (int *)malloc(sizeof(int) * V);
    if (!path) {
        fprintf(stderr, "path alloc failed\n");
        exit(1);
    }

    /* 도착점에서 prev를 따라 출발점까지 거꾸로 수집 */
    int len = 0;
    for (int v = dst; v != -1; v = prev[v])
        path[len++] = v;

    printf("최단 이동 시간: %d\n", dist[dst]);
    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");

    /* 거꾸로 모았으니 뒤에서부터 출력하면 출발점 -> 도착점 순서 */
    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)%s", r, c, i > 0 ? " -> " : "\n");
    }

    (void)src;
    free(path);
}

/* ---------- 그래프 생성 ---------- */
static void build_grid(unsigned int seed)
{
    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = id_of(r, c);
            if (c + 1 < COLS) add_road(u, id_of(r, c + 1), rand() % 100 + 1); /* 오른쪽 */
            if (r + 1 < ROWS) add_road(u, id_of(r + 1, c), rand() % 100 + 1); /* 아래쪽 */
        }
    }
}

int main(void)
{
    int sr, sc, er, ec;

    head  = (int *)malloc(sizeof(int) * V);
    edges = (Edge *)malloc(sizeof(Edge) * E);
    int *dist = (int *)malloc(sizeof(int) * V);
    int *prev = (int *)malloc(sizeof(int) * V);
    if (!head || !edges || !dist || !prev) {
        fprintf(stderr, "memory alloc failed\n");
        return 1;
    }

    for (int i = 0; i < V; i++) head[i] = -1;
    build_grid(12345);   /* 시드를 고정해 매번 같은 도시를 만든다 */

    printf("출발 교차로 (행 열)와 도착 교차로 (행 열)를 입력하세요 (0~%d): ", ROWS - 1);
    if (scanf("%d %d %d %d", &sr, &sc, &er, &ec) != 4 ||
        sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        er < 0 || er >= ROWS || ec < 0 || ec >= COLS) {
        fprintf(stderr, "잘못된 입력입니다.\n");
        return 1;
    }

    int src = id_of(sr, sc);
    int dst = id_of(er, ec);

    dijkstra(src, dst, dist, prev);
    print_path(src, dst, dist, prev);

    free(head);
    free(edges);
    free(dist);
    free(prev);
    return 0;
}
```

## 실행 예

```
$ gcc -O2 -o city dijkstra_city.c
$ ./city
출발 교차로 (행 열)와 도착 교차로 (행 열)를 입력하세요 (0~999): 0 0 999 999
최단 이동 시간: ...
지나는 교차로 수: ...
경로 (행, 열):
(0, 0) -> (0, 1) -> ... -> (999, 999)
```

출력 숫자는 시드에 따라 달라집니다. (0,0)에서 (999,999)까지 가면 경로에 교차로가 최소 1,999개 들어가므로 출력이 꽤 깁니다. 필요하면 파일로 리다이렉트해서 보세요.

## 코드 설명 몇 가지

- **인접 리스트**: 교차로마다 동적 배열을 따로 두는 대신, 간선 하나의 배열에 `next` 인덱스로 연결 리스트를 만드는 방식(흔히 "체인 전방향 별" 또는 `head/next` 방식이라고 부름)을 썼습니다. `malloc`을 두 번만 하면 되므로 100만 개 노드에서도 빠르고 단순합니다.
- **힙**: `heap_push`는 맨 끝에 넣고 부모와 비교하며 올리고, `heap_pop`은 루트를 꺼낸 뒤 마지막 원소를 루트로 옮겨 자식과 비교하며 내립니다. 교환(swap) 대신 빈자리를 옮기고 마지막에 한 번만 쓰는 방식이라 조금 더 빠릅니다.
- **조기 종료**: 낡지 않은 항목으로 목적지가 꺼내지는 순간 그 거리는 확정이므로 바로 멈춥니다. 출발점과 도착점이 가까우면 훨씬 빨리 끝납니다.
- **경로 복원**: `prev[v]`에 "v로 오기 직전 교차로"를 기록해 두고, 도착점에서 `prev`를 따라 -1이 나올 때까지 거슬러 올라갑니다. 거꾸로 모였으니 뒤에서부터 출력하면 출발점에서 도착점 순서가 됩니다.

## 시간 복잡도

힙에 들어가는 항목은 최대 E+1개(E = 방향 간선 수)이고, 각 삽입과 꺼내기가 O(log E)이므로 전체는 O(E log E)입니다. 격자에서는 E ≈ 4V이고 log E ≤ 2 log V이므로 O(V log V)와 같은 수준입니다. decrease-key가 있는 힙과 비교해 점근적으로는 차이가 없고, 대신 힙에 낡은 항목이 섞이는 만큼 메모리를 더 씁니다. 100만 노드 기준으로 `-O2` 컴파일 시 보통 1초 안팎이면 끝납니다.
