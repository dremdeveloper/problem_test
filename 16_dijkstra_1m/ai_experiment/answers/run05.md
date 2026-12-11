아래는 1000×1000 바둑판 도시(교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드입니다. 요청하신 조건을 모두 지켰습니다.

- 그래프는 인접 리스트로 저장합니다. 노드마다 따로 malloc 하지 않고 `head / next / to / w` 배열로 만들었습니다.
- 우선순위 큐는 배열로 만든 최소 힙이고, 삽입(push)과 최솟값 꺼내기(pop)만 있습니다.
- 최단 경로를 `prev` 배열로 거꾸로 따라가서 지나는 교차로 목록을 출력합니다.

## 먼저 알아 둘 점: decrease-key가 없을 때

힙에 "우선순위 낮추기"가 없으면 보통 **지연 삭제(lazy deletion)** 방식을 씁니다.

1. 어떤 교차로까지의 거리가 더 짧아지면, 기존 원소를 고치는 대신 `(새 거리, 교차로)`를 힙에 **새로 넣습니다.** 그래서 같은 교차로가 힙에 여러 번 들어 있을 수 있습니다.
2. 힙에서 꺼낸 원소의 거리가 `dist[교차로]`보다 크면, 이미 더 짧은 거리로 처리된 오래된 원소이므로 그냥 버립니다.

이렇게 하면 힙 크기는 교차로 수(V)가 아니라 **간선 수(E)** 를 기준으로 잡아야 합니다. 거리가 갱신될 때마다 push가 한 번씩 일어나고, 갱신은 간선 하나당 많아야 한 번이기 때문입니다. 힙 배열을 100만 칸으로만 잡으면 넘칠 수 있으니 주의해야 합니다.

- 교차로 수 V = 1000 × 1000 = 1,000,000
- 도로(양방향) 수 = 가로 1000×999 + 세로 999×1000 = 1,998,000
- 인접 리스트의 방향 간선 수 E = 1,998,000 × 2 = 3,996,000
- 힙 최대 크기 ≤ E + 1 (처음 출발점을 넣는 1번 포함)

시간 복잡도는 O(E log E)이고, log E와 log V는 상수 배 차이라서 실제로는 decrease-key 버전과 비슷하게 동작합니다.

## 거리 자료형

간선 가중치가 최대 100이고 최단 경로는 많아야 V-1개의 간선을 지나므로, 최댓값은 100 × 999,999 ≈ 1억으로 `int` 범위(약 21억) 안에 들어갑니다. 그래도 가중치 범위를 나중에 바꿀 수도 있어서 넉넉하게 `long long`을 썼습니다.

## 메모리

배열이 커서 전부 `malloc`으로 힙 메모리에 잡았습니다. 지역 변수로 선언하면 스택 오버플로가 납니다. 대략적인 사용량은 다음과 같습니다.

- 인접 리스트(next, to, w): 약 400만 × 12바이트 ≈ 48MB
- dist(long long), prev, head, visited: 약 17MB
- 힙(거리 8바이트 + 노드 4바이트, 구조체 패딩 포함 16바이트) × 400만 ≈ 64MB

합쳐서 130MB 안팎입니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define V (ROWS * COLS)
/* 방향 간선 수: (가로 도로 + 세로 도로) * 2 */
#define E (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS))

#define INF LLONG_MAX

/* ---------------- 인접 리스트 ---------------- */
static int *head;   /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
static int *nxt;    /* nxt[e]: 같은 출발점의 다음 간선 번호 */
static int *to;     /* to[e]: 간선 e의 도착 교차로 */
static int *wt;     /* wt[e]: 간선 e의 이동 시간 (1~100) */
static int edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    to[edge_cnt] = v;
    wt[edge_cnt] = w;
    nxt[edge_cnt] = head[u];
    head[u] = edge_cnt;
    edge_cnt++;
}

/* 양방향 도로 하나 = 방향 간선 두 개 */
static void add_road(int u, int v, int w)
{
    add_edge(u, v, w);
    add_edge(v, u, w);
}

static int id(int r, int c) { return r * COLS + c; }

/* ---------------- 배열 기반 최소 힙 ---------------- */
typedef struct {
    long long dist;
    int node;
} HeapItem;

typedef struct {
    HeapItem *a;
    int size;
    int cap;
} MinHeap;

static void heap_init(MinHeap *h, int cap)
{
    h->a = (HeapItem *)malloc(sizeof(HeapItem) * cap);
    if (h->a == NULL) {
        fprintf(stderr, "힙 메모리 할당 실패\n");
        exit(1);
    }
    h->size = 0;
    h->cap = cap;
}

static void heap_free(MinHeap *h)
{
    free(h->a);
    h->a = NULL;
    h->size = h->cap = 0;
}

static int heap_empty(const MinHeap *h) { return h->size == 0; }

/* 삽입: 맨 끝에 넣고 위로 올림 */
static void heap_push(MinHeap *h, long long dist, int node)
{
    if (h->size >= h->cap) {
        fprintf(stderr, "힙이 가득 찼습니다 (cap=%d)\n", h->cap);
        exit(1);
    }
    int i = h->size++;
    HeapItem item = { dist, node };

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->a[parent].dist <= item.dist) break;
        h->a[i] = h->a[parent];   /* 부모를 아래로 내림 */
        i = parent;
    }
    h->a[i] = item;
}

/* 최솟값 꺼내기: 루트를 반환하고, 마지막 원소를 루트에서 아래로 내림 */
static HeapItem heap_pop(MinHeap *h)
{
    HeapItem top = h->a[0];
    HeapItem last = h->a[--h->size];
    int i = 0;

    while (1) {
        int left = 2 * i + 1;
        if (left >= h->size) break;
        int child = left;
        int right = left + 1;
        if (right < h->size && h->a[right].dist < h->a[left].dist)
            child = right;
        if (last.dist <= h->a[child].dist) break;
        h->a[i] = h->a[child];    /* 더 작은 자식을 위로 올림 */
        i = child;
    }
    if (h->size > 0) h->a[i] = last;
    return top;
}

/* ---------------- 다익스트라 ---------------- */
static void dijkstra(int src, long long *dist, int *prev)
{
    char *done = (char *)calloc(V, 1);
    MinHeap h;

    if (done == NULL) {
        fprintf(stderr, "메모리 할당 실패\n");
        exit(1);
    }

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    /* decrease-key가 없으므로 같은 노드가 여러 번 들어갈 수 있음.
       push는 출발점 1번 + 거리 갱신 때마다 1번이고,
       갱신은 간선 하나당 많아야 1번이므로 E + 1이면 충분하다. */
    heap_init(&h, E + 1);

    dist[src] = 0;
    heap_push(&h, 0, src);

    while (!heap_empty(&h)) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 지연 삭제: 이미 확정됐거나 오래된 원소면 버린다 */
        if (done[u] || cur.dist > dist[u]) continue;
        done[u] = 1;

        for (int e = head[u]; e != -1; e = nxt[e]) {
            int v = to[e];
            long long nd = dist[u] + wt[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);
            }
        }
    }

    heap_free(&h);
    free(done);
}

/* ---------------- 경로 출력 ---------------- */
static void print_path(int src, int dst, const long long *dist, const int *prev)
{
    if (dist[dst] == INF) {
        printf("(%d, %d)에서 (%d, %d)로 가는 경로가 없습니다.\n",
               src / COLS, src % COLS, dst / COLS, dst % COLS);
        return;
    }

    /* 경로 길이는 최대 V개이므로 배열도 malloc으로 잡는다 */
    int *path = (int *)malloc(sizeof(int) * V);
    int len = 0;
    if (path == NULL) {
        fprintf(stderr, "메모리 할당 실패\n");
        exit(1);
    }

    /* 도착점에서 prev를 따라 출발점까지 거꾸로 이동 */
    for (int v = dst; v != -1; v = prev[v])
        path[len++] = v;

    printf("최단 이동 시간: %lld\n", dist[dst]);
    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");

    /* 거꾸로 쌓았으니 뒤에서부터 출력하면 출발점 -> 도착점 순서 */
    for (int i = len - 1; i >= 0; i--) {
        printf("(%d, %d)", path[i] / COLS, path[i] % COLS);
        if (i > 0) printf(" -> ");
        if ((len - 1 - i) % 8 == 7) printf("\n");  /* 한 줄에 8개씩 */
    }
    printf("\n");

    free(path);
}

/* ---------------- 그래프 만들기 ---------------- */
static void build_grid(unsigned int seed)
{
    head = (int *)malloc(sizeof(int) * V);
    nxt  = (int *)malloc(sizeof(int) * E);
    to   = (int *)malloc(sizeof(int) * E);
    wt   = (int *)malloc(sizeof(int) * E);
    if (!head || !nxt || !to || !wt) {
        fprintf(stderr, "그래프 메모리 할당 실패\n");
        exit(1);
    }

    for (int i = 0; i < V; i++) head[i] = -1;

    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            /* 오른쪽 교차로와 잇는 도로 */
            if (c + 1 < COLS)
                add_road(id(r, c), id(r, c + 1), rand() % 100 + 1);
            /* 아래쪽 교차로와 잇는 도로 */
            if (r + 1 < ROWS)
                add_road(id(r, c), id(r + 1, c), rand() % 100 + 1);
        }
    }
}

static void free_grid(void)
{
    free(head);
    free(nxt);
    free(to);
    free(wt);
}

int main(int argc, char *argv[])
{
    /* 사용법: ./a.out [출발행 출발열 도착행 도착열] [시드] */
    int sr = 0, sc = 0, dr = ROWS - 1, dc = COLS - 1;
    unsigned int seed = 12345;

    if (argc >= 5) {
        sr = atoi(argv[1]);
        sc = atoi(argv[2]);
        dr = atoi(argv[3]);
        dc = atoi(argv[4]);
    }
    if (argc >= 6) seed = (unsigned int)strtoul(argv[5], NULL, 10);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        dr < 0 || dr >= ROWS || dc < 0 || dc >= COLS) {
        fprintf(stderr, "좌표는 0 ~ %d 범위여야 합니다.\n", ROWS - 1);
        return 1;
    }

    build_grid(seed);

    long long *dist = (long long *)malloc(sizeof(long long) * V);
    int *prev = (int *)malloc(sizeof(int) * V);
    if (!dist || !prev) {
        fprintf(stderr, "메모리 할당 실패\n");
        return 1;
    }

    int src = id(sr, sc);
    int dst = id(dr, dc);

    dijkstra(src, dist, prev);
    print_path(src, dst, dist, prev);

    free(dist);
    free(prev);
    free_grid();
    return 0;
}
```

## 컴파일과 실행

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                    # (0,0) -> (999,999), 시드 12345
./dijkstra 0 0 500 700        # 출발점과 도착점 지정
./dijkstra 0 0 999 999 777    # 시드까지 지정
```

`-O2`로 컴파일하면 보통 1초 안팎에 끝납니다.

## 코드에서 짚어 둘 부분

1. **힙 용량을 E + 1로 잡은 이유**
   decrease-key가 없어서 같은 교차로가 힙에 여러 번 들어갑니다. 교차로 수(100만)로만 잡으면 중간에 넘칠 수 있습니다. 간선 하나는 그 출발점이 확정될 때 딱 한 번만 검사되므로, push는 많아야 간선 수만큼 일어납니다.

2. **`done` 배열과 `cur.dist > dist[u]` 검사**
   둘 중 하나만 있어도 동작하지만, 함께 두면 의도가 분명해집니다. 같은 거리로 두 번 들어간 원소는 `cur.dist > dist[u]`로 걸러지지 않기 때문에 `done` 검사가 있으면 인접 간선을 두 번 훑는 일이 없습니다. (이 코드는 `nd < dist[v]`일 때만 push하므로 같은 거리로 두 번 들어가는 일은 실제로 없지만, 안전장치로 두었습니다.)

3. **도착점에 도달하면 바로 멈추고 싶다면**
   지금은 출발점에서 모든 교차로까지 거리를 구합니다. 두 교차로 사이 경로만 필요하면 `done[u] = 1;` 바로 뒤에 `if (u == dst) break;`를 넣어 일찍 끝낼 수 있습니다. 이때는 `dijkstra` 함수에 `dst`를 인자로 넘겨 주면 됩니다.

4. **경로 출력 양**
   바둑판에서 (0,0)에서 (999,999)까지 가면 경로가 최소 1,999개 교차로를 지납니다. 화면에 다 찍기 부담스러우면 출력을 파일로 돌리세요 (`./dijkstra > path.txt`).

5. **실제 데이터를 쓰려면**
   지금은 `rand()`로 이동 시간을 만들었습니다. 파일에서 도로 정보를 읽어 오려면 `build_grid`에서 `rand() % 100 + 1` 대신 읽은 값을 `add_road`에 넘기면 됩니다. 나머지 다익스트라와 힙 코드는 그대로 쓸 수 있습니다.
