바둑판 도시(1000 × 1000, 교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드입니다. 요구하신 조건을 아래처럼 맞췄습니다.

- 그래프는 **배열 기반 인접 리스트**(`head` / `next` / `to` / `w`)로 저장합니다.
- 우선순위 큐는 **배열로 만든 최소 힙**을 직접 구현했고, 연산은 `push`(삽입)와 `pop`(최솟값 꺼내기) 두 개뿐입니다.
- 힙에 decrease-key가 없으므로, 거리가 갱신될 때마다 **새 항목을 그냥 다시 넣고**, 꺼낼 때 `d > dist[u]`이면 이미 처리된 낡은 항목으로 보고 건너뜁니다(lazy deletion).
- `prev[]` 배열에 직전 교차로를 기록해 두고, 도착점에서 출발점까지 **거꾸로 따라가** 경로를 복원한 뒤 출발점 → 도착점 순서로 출력합니다.

## 크기 계산

| 항목 | 개수 |
|---|---|
| 교차로(정점) | 1000 × 1000 = 1,000,000 |
| 가로 도로 | 1000 × 999 = 999,000 |
| 세로 도로 | 999 × 1000 = 999,000 |
| 양방향 간선(인접 리스트 항목) | 1,998,000 × 2 = 3,996,000 |

decrease-key 없이 중복 삽입을 하므로 힙에 들어가는 항목 수는 최대 "간선 수 + 1"입니다. 그래서 힙 용량을 `간선 수 + 1`로 잡으면 넘칠 일이 없습니다. 배열이 크기 때문에 전부 `malloc`으로 힙 메모리에 잡았습니다(스택에 두면 스택 오버플로가 납니다). 전체 메모리는 대략 100MB 정도입니다.

거리 최댓값은 최악이라도 (정점 수 − 1) × 100 = 약 1억이므로 `int`로 충분하지만, 안전하게 `long long`을 써도 됩니다. 여기서는 `int`를 썼습니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)                         /* 교차로 수 */
#define M    (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS)) /* 방향 간선 수 */
#define INF  INT_MAX

/* ---------------- 인접 리스트 (배열 기반) ---------------- */
static int *head;   /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
static int *nxt;    /* nxt[e]: 같은 정점에서 나가는 다음 간선 번호 */
static int *to;     /* to[e]: 간선 e의 도착 정점 */
static int *wt;     /* wt[e]: 간선 e의 이동 시간 */
static int edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    to[edge_cnt]  = v;
    wt[edge_cnt]  = w;
    nxt[edge_cnt] = head[u];
    head[u] = edge_cnt++;
}

static int id_of(int r, int c) { return r * COLS + c; }

/* ---------------- 배열 최소 힙 (삽입, 최솟값 꺼내기만) ---------------- */
typedef struct {
    int dist;   /* 우선순위(지금까지 알려진 거리) */
    int node;   /* 교차로 번호 */
} HeapItem;

static HeapItem *heap;
static int heap_size = 0;
static int heap_cap  = 0;

static void heap_push(int dist, int node)
{
    if (heap_size >= heap_cap) {
        fprintf(stderr, "heap overflow\n");
        exit(1);
    }
    int i = heap_size++;
    /* 부모보다 작으면 위로 올림 */
    while (i > 0) {
        int p = (i - 1) / 2;
        if (heap[p].dist <= dist) break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i].dist = dist;
    heap[i].node = node;
}

/* 최솟값을 꺼내 out에 담는다. 힙이 비었으면 0 반환 */
static int heap_pop(HeapItem *out)
{
    if (heap_size == 0) return 0;
    *out = heap[0];
    HeapItem last = heap[--heap_size];
    int i = 0;
    /* 마지막 원소를 루트에 놓고 아래로 내림 */
    while (1) {
        int l = 2 * i + 1;
        if (l >= heap_size) break;
        int r = l + 1;
        int c = (r < heap_size && heap[r].dist < heap[l].dist) ? r : l;
        if (last.dist <= heap[c].dist) break;
        heap[i] = heap[c];
        i = c;
    }
    if (heap_size > 0) heap[i] = last;
    return 1;
}

/* ---------------- 그래프 만들기 ---------------- */
static void build_grid(unsigned int seed)
{
    srand(seed);
    for (int u = 0; u < N; u++) head[u] = -1;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = id_of(r, c);
            if (c + 1 < COLS) {                 /* 오른쪽 도로 */
                int v = id_of(r, c + 1);
                int w = rand() % 100 + 1;       /* 1 ~ 100 */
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

/* ---------------- 다익스트라 ---------------- */
static int *dist;
static int *prev_node;

static void dijkstra(int s, int t)
{
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev_node[i] = -1;
    }
    dist[s] = 0;
    heap_size = 0;
    heap_push(0, s);

    HeapItem cur;
    while (heap_pop(&cur)) {
        int u = cur.node;
        int d = cur.dist;

        /* decrease-key가 없어서 같은 정점이 여러 번 들어 있을 수 있음.
           이미 더 짧은 거리로 확정된 정점이면 낡은 항목이므로 버린다. */
        if (d > dist[u]) continue;

        if (u == t) break;   /* 도착점이 확정되면 바로 종료 */

        for (int e = head[u]; e != -1; e = nxt[e]) {
            int v  = to[e];
            int nd = d + wt[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev_node[v] = u;
                heap_push(nd, v);   /* 갱신 대신 새로 삽입 */
            }
        }
    }
}

/* ---------------- 경로 출력 ---------------- */
static void print_path(int s, int t)
{
    if (dist[t] == INF) {
        printf("경로가 없습니다.\n");
        return;
    }

    /* 도착점에서 prev를 따라 거꾸로 올라가며 저장 */
    int *path = (int *)malloc(sizeof(int) * N);
    if (!path) { fprintf(stderr, "malloc failed\n"); exit(1); }

    int len = 0;
    for (int v = t; v != -1; v = prev_node[v]) {
        path[len++] = v;
        if (v == s) break;
    }

    printf("최단 시간: %d\n", dist[t]);
    printf("지나는 교차로 수: %d\n", len);
    printf("경로 (행, 열):\n");

    /* 거꾸로 저장했으니 뒤에서부터 출력하면 출발 -> 도착 순서 */
    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)", r, c);
        if (i > 0) printf(" -> ");
        if ((len - 1 - i) % 10 == 9) printf("\n");  /* 10개마다 줄바꿈 */
    }
    printf("\n");

    free(path);
}

int main(int argc, char *argv[])
{
    /* 기본값: (0,0)에서 (999,999)까지 */
    int sr = 0, sc = 0, tr = ROWS - 1, tc = COLS - 1;
    if (argc == 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        tr = atoi(argv[3]); tc = atoi(argv[4]);
    }
    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        tr < 0 || tr >= ROWS || tc < 0 || tc >= COLS) {
        fprintf(stderr, "좌표 범위는 0 ~ %d 입니다.\n", ROWS - 1);
        return 1;
    }

    head      = (int *)malloc(sizeof(int) * N);
    nxt       = (int *)malloc(sizeof(int) * M);
    to        = (int *)malloc(sizeof(int) * M);
    wt        = (int *)malloc(sizeof(int) * M);
    dist      = (int *)malloc(sizeof(int) * N);
    prev_node = (int *)malloc(sizeof(int) * N);
    heap_cap  = M + 1;                       /* 중복 삽입 최대치 */
    heap      = (HeapItem *)malloc(sizeof(HeapItem) * heap_cap);

    if (!head || !nxt || !to || !wt || !dist || !prev_node || !heap) {
        fprintf(stderr, "메모리 할당 실패\n");
        return 1;
    }

    build_grid(12345);   /* 시드를 고정해 매번 같은 도시가 만들어지게 함 */

    int s = id_of(sr, sc);
    int t = id_of(tr, tc);
    dijkstra(s, t);
    print_path(s, t);

    free(head); free(nxt); free(to); free(wt);
    free(dist); free(prev_node); free(heap);
    return 0;
}
```

## 컴파일과 실행

```bash
gcc -O2 -o dijkstra dijkstra.c
./dijkstra                 # (0,0) -> (999,999)
./dijkstra 10 20 500 700   # (10,20) -> (500,700)
```

## 핵심 포인트 정리

1. **decrease-key가 없을 때의 처리**
   보통 다익스트라는 "힙 안에 있는 정점의 거리를 줄이는" 연산이 필요하지만, 여기서는 그 대신 더 짧은 거리를 찾을 때마다 `(새 거리, 정점)`을 힙에 하나 더 넣습니다. 그러면 같은 정점이 힙에 여러 번 들어 있게 되는데, 가장 작은 거리 항목이 먼저 나오므로 그때 처리하고, 나중에 나오는 큰 거리 항목은 `if (d > dist[u]) continue;`로 버립니다. 이 한 줄이 빠지면 같은 정점을 여러 번 확장해서 느려집니다.

2. **힙 크기**
   삽입은 "거리 갱신이 성공할 때"만 일어나므로 전체 삽입 횟수는 방향 간선 수(약 400만) + 1(출발점)을 넘지 않습니다. 그래서 `M + 1`로 잡았습니다.

3. **시간 복잡도**
   힙에 최대 E개가 들어가므로 O(E log E)이고, E ≈ 4×10⁶이면 log E ≈ 22 정도입니다. `-O2`로 컴파일하면 보통 1초 안팎에 끝납니다. `u == t`일 때 바로 멈추므로 가까운 두 점이면 훨씬 빨리 끝납니다.

4. **경로 복원**
   `prev_node[v]`에는 "v에 가장 짧게 도착할 때 직전에 거친 교차로"가 들어 있습니다. 도착점에서 이것을 따라 출발점까지 올라가면 경로가 거꾸로 얻어지고, 이를 뒤집어 출력합니다. 바둑판에서는 경로가 지그재그로 꺾여도 최대 100만 개를 넘지 않으므로 `path` 배열을 N 크기로 잡았습니다.

5. **입력을 파일로 받고 싶다면**
   지금은 `rand()`로 도로 시간을 만들었는데, 실제 데이터를 쓰려면 `build_grid()` 안에서 `rand() % 100 + 1` 대신 `scanf`로 읽은 값을 넣으면 됩니다. 나머지 코드는 그대로 쓸 수 있습니다.
