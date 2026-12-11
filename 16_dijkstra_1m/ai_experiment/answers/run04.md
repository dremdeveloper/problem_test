아래는 1000 × 1000 바둑판 도시(교차로 100만 개)에서 두 교차로 사이의 최단 경로를 구하는 C 코드입니다.

## 설계 요약

**1. 그래프 표현 (인접 리스트)**
- 교차로 `(r, c)`의 번호는 `r * 1000 + c`입니다.
- 교차로마다 오른쪽 이웃, 아래쪽 이웃과 도로로 이어지고, 도로는 양방향입니다. 그래서 간선 하나를 넣을 때 방향 간선 두 개를 넣습니다.
  - 가로 도로: 1000 × 999개, 세로 도로: 999 × 1000개를 합해 1,998,000개
  - 방향 간선: 3,996,000개
- 노드가 100만 개나 되므로 노드마다 `malloc`을 하면 느리고 메모리도 조각납니다. 그래서 `head / next / to / weight` 배열로 만든 **배열 기반 연결 리스트**(흔히 "체인 전방향 별" 방식이라고 부릅니다)를 썼습니다. 인접 리스트의 동작은 같고, 메모리는 한 번에 잡습니다.

**2. 우선순위 큐: decrease-key가 없는 최소 힙 (지연 삭제)**
- 힙에는 `push`(삽입)와 `pop`(최솟값 꺼내기)만 있습니다.
- 어떤 교차로의 거리가 더 짧게 갱신되면, 기존 원소를 고치지 않고 `(새 거리, 교차로)`를 **새로 하나 더 넣습니다**.
- 그러면 힙 안에 같은 교차로가 여러 번 들어 있을 수 있습니다. 꺼낼 때 `꺼낸 거리 > dist[u]`이면 이미 더 짧은 거리로 처리된 낡은 항목이므로 그냥 버립니다. 이 방식을 **lazy deletion(지연 삭제)** 이라고 합니다.
- 힙에 들어가는 원소 수는 최대 `1 + (거리 갱신 횟수) ≤ 1 + 간선 수`입니다. 그래서 시간 복잡도는 O(E log E)이고, E가 V의 4배 정도라서 log E와 log V의 차이는 거의 없습니다.
- 힙 배열은 처음에 적당한 크기로 잡고, 가득 차면 두 배로 늘립니다.

**3. 경로 복원**
- 거리를 갱신할 때 `prev[v] = u`로 "어디서 왔는지"를 기록합니다.
- 도착점에서 `prev`를 따라 출발점까지 거꾸로 가며 교차로를 모은 뒤, 뒤집어서 출발점 → 도착점 순서로 출력합니다.

**4. 거리 자료형**
- 최악이어도 경로 길이는 (노드 수) × 100 = 1억 정도라서 `int`로도 담기지만, 여유 있게 `long long`을 썼습니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)
/* 양방향 도로 → 방향 간선 2개씩 */
#define MAX_EDGES (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS))
#define INF  0x3f3f3f3f3f3f3f3fLL

/* ---------------- 인접 리스트 (배열 기반 연결 리스트) ---------------- */
static int head[N];          /* head[u]: u에서 나가는 첫 간선 번호, -1이면 없음 */
static int nxt[MAX_EDGES];   /* 같은 출발점의 다음 간선 번호 */
static int to[MAX_EDGES];    /* 간선의 도착 교차로 */
static int wt[MAX_EDGES];    /* 간선의 이동 시간 (1~100) */
static int edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    to[edge_cnt]  = v;
    wt[edge_cnt]  = w;
    nxt[edge_cnt] = head[u];
    head[u]       = edge_cnt++;
}

static void add_road(int u, int v, int w)   /* 양방향 도로 */
{
    add_edge(u, v, w);
    add_edge(v, u, w);
}

/* ---------------- 배열 기반 최소 힙 (삽입 / 최솟값 꺼내기만) ---------------- */
typedef struct {
    long long dist;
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
    if (h->data == NULL) {
        fprintf(stderr, "heap malloc 실패\n");
        exit(1);
    }
    h->size = 0;
    h->cap  = cap;
}

static void heap_free(MinHeap *h)
{
    free(h->data);
    h->data = NULL;
    h->size = h->cap = 0;
}

static void heap_push(MinHeap *h, long long dist, int node)
{
    if (h->size == h->cap) {                       /* 가득 차면 두 배로 */
        int new_cap = h->cap * 2;
        HeapItem *p = (HeapItem *)realloc(h->data, sizeof(HeapItem) * new_cap);
        if (p == NULL) {
            fprintf(stderr, "heap realloc 실패\n");
            exit(1);
        }
        h->data = p;
        h->cap  = new_cap;
    }

    /* 맨 끝에 넣고 위로 올리기 (sift-up) */
    int i = h->size++;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent].dist <= dist) break;
        h->data[i] = h->data[parent];
        i = parent;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

/* 비어 있지 않을 때만 호출 */
static HeapItem heap_pop(MinHeap *h)
{
    HeapItem top  = h->data[0];
    HeapItem last = h->data[--h->size];

    /* 마지막 원소를 루트에 두고 아래로 내리기 (sift-down) */
    int i = 0;
    while (1) {
        int child = 2 * i + 1;
        if (child >= h->size) break;
        if (child + 1 < h->size && h->data[child + 1].dist < h->data[child].dist)
            child++;
        if (last.dist <= h->data[child].dist) break;
        h->data[i] = h->data[child];
        i = child;
    }
    if (h->size > 0)
        h->data[i] = last;

    return top;
}

/* ---------------- 다익스트라 ---------------- */
static long long dist_arr[N];
static int       prev_arr[N];

static long long dijkstra(int src, int dst)
{
    for (int i = 0; i < N; i++) {
        dist_arr[i] = INF;
        prev_arr[i] = -1;
    }

    MinHeap h;
    heap_init(&h, 1 << 20);          /* 처음엔 약 100만 칸, 부족하면 자동으로 늘어남 */

    dist_arr[src] = 0;
    heap_push(&h, 0, src);

    while (h.size > 0) {
        HeapItem cur = heap_pop(&h);
        int u = cur.node;

        /* 지연 삭제: 이미 더 짧은 거리로 처리된 낡은 항목이면 버림 */
        if (cur.dist > dist_arr[u]) continue;

        /* 도착점이 힙에서 처음 확정되면 그게 최단 거리 */
        if (u == dst) break;

        for (int e = head[u]; e != -1; e = nxt[e]) {
            int v = to[e];
            long long nd = cur.dist + wt[e];
            if (nd < dist_arr[v]) {
                dist_arr[v] = nd;
                prev_arr[v] = u;
                heap_push(&h, nd, v);   /* decrease-key 대신 새로 삽입 */
            }
        }
    }

    heap_free(&h);
    return dist_arr[dst];
}

/* ---------------- 경로 출력 ---------------- */
static void print_path(int src, int dst)
{
    /* 도착점에서 prev를 따라 거꾸로 모음 */
    int *path = (int *)malloc(sizeof(int) * N);
    if (path == NULL) {
        fprintf(stderr, "path malloc 실패\n");
        exit(1);
    }

    int len = 0;
    for (int v = dst; v != -1; v = prev_arr[v]) {
        path[len++] = v;
        if (v == src) break;
    }

    if (path[len - 1] != src) {
        printf("경로를 복원할 수 없습니다.\n");
        free(path);
        return;
    }

    printf("지나는 교차로 수: %d개\n", len);
    printf("경로 (행, 열):\n");
    for (int i = len - 1; i >= 0; i--) {          /* 뒤집어서 출발점부터 출력 */
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)", r, c);
        if (i > 0) printf(" -> ");
        if ((len - 1 - i) % 10 == 9) printf("\n");   /* 10개마다 줄바꿈 */
    }
    printf("\n");

    free(path);
}

/* ---------------- 그래프 생성 ---------------- */
static void build_grid(unsigned int seed)
{
    for (int i = 0; i < N; i++) head[i] = -1;
    edge_cnt = 0;

    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = r * COLS + c;
            if (c + 1 < COLS)                        /* 오른쪽 도로 */
                add_road(u, u + 1, rand() % 100 + 1);
            if (r + 1 < ROWS)                        /* 아래쪽 도로 */
                add_road(u, u + COLS, rand() % 100 + 1);
        }
    }
}

int main(int argc, char *argv[])
{
    int sr = 0, sc = 0, tr = ROWS - 1, tc = COLS - 1;
    unsigned int seed = 12345;

    /* 사용법: ./dijkstra [출발행 출발열 도착행 도착열 [시드]] */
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
    printf("교차로 %d개, 방향 간선 %d개로 그래프 생성 완료\n", N, edge_cnt);

    int src = sr * COLS + sc;
    int dst = tr * COLS + tc;

    long long d = dijkstra(src, dst);
    if (d >= INF) {
        printf("(%d, %d)에서 (%d, %d)로 가는 경로가 없습니다.\n", sr, sc, tr, tc);
        return 0;
    }

    printf("(%d, %d) -> (%d, %d) 최단 이동 시간: %lld\n", sr, sc, tr, tc, d);
    print_path(src, dst);
    return 0;
}
```

## 컴파일과 실행

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                    # (0,0) -> (999,999), 시드 12345
./dijkstra 10 20 900 870      # 출발/도착 지정
./dijkstra 0 0 999 999 777    # 시드까지 지정
```

## 참고할 점

- **메모리**: 인접 리스트 배열(`head`, `nxt`, `to`, `wt`)이 약 52MB, `dist`/`prev`가 약 12MB입니다. 큰 배열을 함수 안의 지역 변수로 두면 스택 오버플로가 나므로 전역(`static`)으로 두었습니다. 힙은 `malloc`으로 잡고 필요할 때 늘립니다.
- **조기 종료**: 도착점이 힙에서 처음 꺼내지는 순간 최단 거리가 확정되므로 `break`로 끝냅니다. 모든 교차로까지의 거리가 필요하면 이 줄만 지우면 됩니다.
- **낡은 항목 검사**: `if (cur.dist > dist_arr[u]) continue;` 한 줄이 decrease-key가 없는 힙에서 다익스트라가 올바르게 돌아가게 해 주는 핵심입니다. 이 줄이 없으면 같은 교차로를 여러 번 처리하면서 시간이 크게 늘어납니다. `visited` 배열을 따로 두고 꺼낼 때 방문 여부로 거르는 방식도 같은 효과입니다.
- **난수**: `rand()`는 구현마다 수열이 달라서, 같은 시드라도 운영체제나 컴파일러가 바뀌면 다른 도시가 만들어질 수 있습니다. 실제 도로 데이터가 있다면 `build_grid` 대신 파일에서 읽어 `add_road`를 호출하도록 바꾸면 됩니다.
- **출력량**: 경로가 보통 2,000개 가까운 교차로를 지나므로 출력이 꽤 깁니다. 필요하면 `./dijkstra > path.txt`처럼 파일로 저장해서 보세요.
