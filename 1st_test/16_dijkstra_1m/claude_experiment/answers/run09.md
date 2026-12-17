1000 × 1000 격자(교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드입니다. 요구하신 조건에 맞춰 이렇게 만들었습니다.

- **그래프**: 인접 리스트로 저장합니다. 노드가 100만 개라 노드마다 `malloc`을 하면 느리고 메모리도 조각나기 때문에, 배열 몇 개로 연결 리스트를 흉내 내는 방식(`head` / `next` / `to` / `weight`, 흔히 "forward star"라고 부릅니다)을 썼습니다.
- **우선순위 큐**: 배열로 만든 최소 힙이고, 연산은 `push`(삽입)와 `pop`(최솟값 꺼내기) 두 개뿐입니다.
- **decrease-key가 없는 문제**: "지연 삭제(lazy deletion)"로 해결합니다. 어떤 교차로의 거리가 줄어들면 기존 원소를 고치는 대신 새 (거리, 교차로) 쌍을 힙에 하나 더 넣습니다. 나중에 힙에서 꺼낸 값이 `dist[u]`보다 크면 이미 더 짧은 경로로 처리된 낡은 원소이므로 그냥 버립니다.
- **경로 복원**: 각 교차로에 "어디서 왔는지"(`prev`)를 기록해 두고, 도착점에서 `prev`를 따라 출발점까지 거꾸로 올라간 뒤, 출발점부터 순서대로 출력합니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)            /* 교차로 수: 1,000,000 */

/* 도로 수: 가로 ROWS*(COLS-1) + 세로 (ROWS-1)*COLS = 1,998,000
   양방향이므로 방향 간선은 그 두 배 */
#define MAX_EDGES (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS))

#define INF INT_MAX

/* ---------------- 인접 리스트 (배열 기반) ---------------- */
static int *head;    /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
static int *nxt;     /* nxt[e]: 같은 출발점의 다음 간선 번호 */
static int *to;      /* to[e]: 간선 e의 도착 교차로 */
static int *weight;  /* weight[e]: 간선 e의 이동 시간 (1~100) */
static int edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    to[edge_cnt] = v;
    weight[edge_cnt] = w;
    nxt[edge_cnt] = head[u];
    head[u] = edge_cnt++;
}

static int id_of(int r, int c) { return r * COLS + c; }

/* ---------------- 배열 기반 최소 힙 ---------------- */
typedef struct {
    int dist;   /* 우선순위: 출발점부터의 거리 */
    int node;   /* 교차로 번호 */
} HeapItem;

typedef struct {
    HeapItem *data;
    int size;
    int cap;
} MinHeap;

static void heap_init(MinHeap *h, int cap)
{
    h->data = (HeapItem *)malloc(sizeof(HeapItem) * cap);
    if (!h->data) { fprintf(stderr, "heap alloc failed\n"); exit(1); }
    h->size = 0;
    h->cap = cap;
}

static void heap_free(MinHeap *h) { free(h->data); }

/* 삽입: 맨 끝에 넣고 부모와 비교하며 위로 올림 */
static void heap_push(MinHeap *h, int dist, int node)
{
    if (h->size == h->cap) {
        int new_cap = h->cap * 2;
        HeapItem *p = (HeapItem *)realloc(h->data, sizeof(HeapItem) * new_cap);
        if (!p) { fprintf(stderr, "heap realloc failed\n"); exit(1); }
        h->data = p;
        h->cap = new_cap;
    }

    int i = h->size++;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent].dist <= dist) break;
        h->data[i] = h->data[parent];   /* 부모를 아래로 내림 */
        i = parent;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

/* 최솟값 꺼내기: 루트를 반환하고, 마지막 원소를 루트 자리에서 아래로 내림.
   호출 전에 size > 0 인지 확인해야 함 */
static HeapItem heap_pop(MinHeap *h)
{
    HeapItem top = h->data[0];
    HeapItem last = h->data[--h->size];

    int i = 0;
    while (1) {
        int child = 2 * i + 1;
        if (child >= h->size) break;
        if (child + 1 < h->size && h->data[child + 1].dist < h->data[child].dist)
            child++;                        /* 두 자식 중 작은 쪽 */
        if (last.dist <= h->data[child].dist) break;
        h->data[i] = h->data[child];        /* 자식을 위로 올림 */
        i = child;
    }
    if (h->size > 0) h->data[i] = last;
    return top;
}

/* ---------------- 다익스트라 ---------------- */
/* dist[], prev[]를 채움. target에 도달하면 바로 종료 */
static void dijkstra(int src, int target, int *dist, int *prev)
{
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    MinHeap h;
    heap_init(&h, 1 << 20);   /* 부족하면 push에서 2배씩 늘어남 */

    dist[src] = 0;
    heap_push(&h, 0, src);

    while (h.size > 0) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 지연 삭제: 이미 더 짧은 거리로 확정된 교차로의 낡은 원소는 버림 */
        if (cur.dist > dist[u]) continue;

        if (u == target) break;   /* 도착점이 확정되면 더 볼 필요 없음 */

        for (int e = head[u]; e != -1; e = nxt[e]) {
            int v = to[e];
            int nd = cur.dist + weight[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);   /* decrease-key 대신 새로 삽입 */
            }
        }
    }

    heap_free(&h);
}

/* ---------------- 그래프 만들기 ---------------- */
/* 각 도로에 1~100 사이의 이동 시간을 무작위로 부여 (양방향 같은 값) */
static void build_grid(unsigned int seed)
{
    head   = (int *)malloc(sizeof(int) * N);
    nxt    = (int *)malloc(sizeof(int) * MAX_EDGES);
    to     = (int *)malloc(sizeof(int) * MAX_EDGES);
    weight = (int *)malloc(sizeof(int) * MAX_EDGES);
    if (!head || !nxt || !to || !weight) {
        fprintf(stderr, "graph alloc failed\n");
        exit(1);
    }
    for (int i = 0; i < N; i++) head[i] = -1;

    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = id_of(r, c);
            if (c + 1 < COLS) {                 /* 오른쪽 도로 */
                int v = id_of(r, c + 1);
                int w = rand() % 100 + 1;
                add_edge(u, v, w);
                add_edge(v, u, w);
            }
            if (r + 1 < ROWS) {                 /* 아래쪽 도로 */
                int v = id_of(r + 1, c);
                int w = rand() % 100 + 1;
                add_edge(u, v, w);
                add_edge(v, u, w);
            }
        }
    }
}

/* ---------------- main ---------------- */
int main(int argc, char *argv[])
{
    /* 사용법: ./a.out [시작행 시작열 도착행 도착열 [seed]] */
    int sr = 0, sc = 0, tr = ROWS - 1, tc = COLS - 1;
    unsigned int seed = 12345;

    if (argc >= 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        tr = atoi(argv[3]); tc = atoi(argv[4]);
    }
    if (argc >= 6) seed = (unsigned int)strtoul(argv[5], NULL, 10);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        tr < 0 || tr >= ROWS || tc < 0 || tc >= COLS) {
        fprintf(stderr, "좌표는 0 ~ %d 범위여야 합니다.\n", ROWS - 1);
        return 1;
    }

    build_grid(seed);

    int *dist = (int *)malloc(sizeof(int) * N);
    int *prev = (int *)malloc(sizeof(int) * N);
    if (!dist || !prev) { fprintf(stderr, "alloc failed\n"); return 1; }

    int src = id_of(sr, sc);
    int dst = id_of(tr, tc);

    dijkstra(src, dst, dist, prev);

    if (dist[dst] == INF) {
        printf("(%d, %d)에서 (%d, %d)로 가는 경로가 없습니다.\n", sr, sc, tr, tc);
        return 0;
    }

    /* 도착점에서 prev를 따라 출발점까지 거꾸로 올라감 */
    int len = 0;
    for (int v = dst; v != -1; v = prev[v]) len++;

    int *path = (int *)malloc(sizeof(int) * len);
    if (!path) { fprintf(stderr, "alloc failed\n"); return 1; }

    int idx = len - 1;
    for (int v = dst; v != -1; v = prev[v]) path[idx--] = v;   /* 뒤에서부터 채움 */

    printf("최단 이동 시간: %d\n", dist[dst]);
    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");
    for (int i = 0; i < len; i++) {
        printf("(%d, %d)", path[i] / COLS, path[i] % COLS);
        if (i + 1 < len) printf(" -> ");
        if ((i + 1) % 10 == 0) printf("\n");    /* 10개마다 줄바꿈 */
    }
    printf("\n");

    free(path);
    free(dist);
    free(prev);
    free(head); free(nxt); free(to); free(weight);
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                      # (0,0) -> (999,999), seed 12345
./dijkstra 0 0 500 700 42       # (0,0) -> (500,700), seed 42
```

## 짚고 넘어갈 점

**1. decrease-key 없이도 정답이 나오는 이유**

거리가 줄어들 때마다 새 원소를 넣으니, 힙 안에 같은 교차로가 여러 번 들어 있을 수 있습니다. 하지만 힙은 항상 가장 작은 거리부터 꺼내므로, 어떤 교차로 `u`가 처음 "유효하게" 꺼내지는 순간의 거리가 곧 최종 최단 거리입니다. 그 뒤에 같은 `u`가 더 큰 거리로 다시 나오면 `cur.dist > dist[u]` 조건에 걸려 버려집니다. 즉 낡은 원소는 꺼내질 때 걸러내는 방식이라 결과는 decrease-key 방식과 같습니다.

또 코드에서는 `nd < dist[v]`처럼 거리가 **엄격하게 줄어들 때만** 넣기 때문에, 한 교차로에 대해 최종 거리와 같은 값을 가진 원소는 딱 하나뿐입니다. 그래서 같은 교차로를 두 번 확정하는 일도 없습니다. (더 안전하게 하고 싶으면 `visited` 배열을 하나 두고 꺼낼 때 확인해도 됩니다.)

**2. 힙 크기**

지연 삭제를 쓰면 힙 원소 수는 교차로 수가 아니라 "거리 갱신 횟수"에 비례합니다. 최악의 경우 방향 간선 수(약 400만) + 1개까지 들어갈 수 있습니다. 그래서 처음 크기를 2^20(약 105만)으로 잡고, 가득 차면 `realloc`으로 두 배씩 늘리게 했습니다. 원소 하나가 8바이트라 최악이어도 32MB 정도입니다. 무작위 가중치 격자에서는 실제로 이보다 훨씬 적게 들어갑니다.

**3. 메모리**

| 배열 | 크기 |
|---|---|
| `head`, `dist`, `prev` | 각 100만 × 4바이트 = 약 4MB |
| `nxt`, `to`, `weight` | 각 약 400만 × 4바이트 = 약 16MB |
| 힙 | 최악 약 32MB |

합쳐도 100MB 안쪽이라 일반 PC에서 문제없습니다. 다만 이 크기의 배열을 `main` 안에 지역 변수로 선언하면 스택이 넘치므로(보통 스택은 1~8MB) 전부 `malloc`으로 잡았습니다.

**4. 거리 값의 범위**

도로 하나가 최대 100이고, 아무리 돌아가도 최단 경로는 모서리에서 모서리까지 곧장 가는 경로(도로 1998개)보다 길 수 없으므로 최단 거리는 최대 199,800 정도입니다. `int`로 충분합니다. 다만 `cur.dist + weight[e]`를 계산할 때 `dist`가 `INF`인 상태로 더하는 일은 없도록(꺼낸 원소는 항상 유한한 거리) 짜 두었으니 오버플로 걱정도 없습니다.

**5. 시간 복잡도**

힙 연산이 최대 E번(E ≈ 400만), 각각 O(log E)이므로 O(E log E)입니다. log E ≤ 2 log V 이므로 보통 O(E log V)라고 씁니다. `-O2`로 컴파일하면 이 크기에서도 1초 안팎이면 끝날 겁니다.

**6. 실제 데이터를 쓰려면**

지금은 `build_grid`에서 `rand()`로 이동 시간을 만들고 있습니다. 실제 도로 데이터가 있다면 이 함수만 파일에서 읽도록 바꾸면 됩니다. 예를 들어 "가로 도로 1000 × 999개, 세로 도로 999 × 1000개의 이동 시간"을 순서대로 읽어 같은 방식으로 `add_edge(u, v, w); add_edge(v, u, w);`를 호출하면 됩니다. 일방통행처럼 방향마다 시간이 다르면 두 방향에 서로 다른 `w`를 넣으면 됩니다.

**7. 경로 출력**

출발점과 도착점이 모서리끼리라면 경로에 교차로가 최소 1999개 들어가므로 출력이 꽤 깁니다. 화면 대신 파일로 보고 싶으면 `./dijkstra > path.txt`처럼 리다이렉트하면 됩니다.
