요청하신 조건(1000×1000 격자, 도로 가중치 1~100, 인접 리스트, 배열 기반 최소 힙, decrease-key 없음, 경로 역추적)을 모두 반영한 C 코드입니다.

## 핵심 아이디어: decrease-key 없이 다익스트라 돌리기

힙에 "우선순위 낮추기" 연산이 없으면, 더 짧은 거리를 찾을 때마다 **같은 노드를 새 거리로 힙에 한 번 더 넣습니다.** 그러면 힙 안에 같은 노드가 여러 개(옛날 거리, 새 거리) 들어 있게 되는데, 꺼낼 때 다음처럼 걸러 내면 됩니다.

```c
if (cur.dist > dist[u]) continue;   // 이미 더 짧은 거리로 처리된 낡은 항목
```

이 방식을 흔히 lazy deletion(지연 삭제)이라고 부릅니다. 힙에 들어가는 항목 수는 최대 "간선 수 + 1"이므로, 힙 배열 크기를 그만큼 잡아 두면 넘칠 일이 없습니다. 시간 복잡도는 O(E log E)이고, E ≈ 4V인 격자 그래프에서는 decrease-key 버전과 사실상 차이가 없습니다.

## 그래프 크기 계산

- 교차로(정점): 1000 × 1000 = 1,000,000개
- 가로 도로: 1000행 × 999개 = 999,000개
- 세로 도로: 999 × 1000열 = 999,000개
- 양방향이므로 방향 간선 수: (999,000 + 999,000) × 2 = **3,996,000개**

배열이 크기 때문에 지역 변수로 잡으면 스택이 터집니다. 그래서 전부 `static` 전역 배열로 잡았습니다(총 100MB 안팎).

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define N (ROWS * COLS)

/* 방향 간선 수: (가로 도로 + 세로 도로) * 2 */
#define MAX_EDGES (2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS))

#define INF INT_MAX

/* ---------------- 인접 리스트 (배열로 만든 연결 리스트) ---------------- */
static int head[N];          /* head[u]: u에서 나가는 첫 간선 번호, 없으면 -1 */
static int nxt[MAX_EDGES];   /* nxt[e]: 같은 출발점의 다음 간선 번호 */
static int to[MAX_EDGES];    /* to[e]: 간선 e의 도착 교차로 */
static int wt[MAX_EDGES];    /* wt[e]: 간선 e의 이동 시간 */
static int edge_cnt = 0;

static void add_edge(int u, int v, int w)
{
    to[edge_cnt] = v;
    wt[edge_cnt] = w;
    nxt[edge_cnt] = head[u];
    head[u] = edge_cnt++;
}

/* 도로는 양방향이므로 같은 시간으로 두 방향 간선을 만든다 */
static void add_road(int u, int v, int w)
{
    add_edge(u, v, w);
    add_edge(v, u, w);
}

static void build_city(unsigned int seed)
{
    srand(seed);
    for (int i = 0; i < N; i++)
        head[i] = -1;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int id = r * COLS + c;
            if (c + 1 < COLS)   /* 오른쪽 교차로와 연결 */
                add_road(id, id + 1, rand() % 100 + 1);
            if (r + 1 < ROWS)   /* 아래쪽 교차로와 연결 */
                add_road(id, id + COLS, rand() % 100 + 1);
        }
    }
}

/* ---------------- 배열 기반 최소 힙 (삽입, 최솟값 꺼내기만) ---------------- */
typedef struct {
    int dist;   /* 우선순위: 시작점부터의 거리 */
    int node;   /* 교차로 번호 */
} HeapNode;

/* 힙에 들어가는 항목은 최대 (간선 수 + 1)개 */
static HeapNode heap[MAX_EDGES + 1];
static int heap_size = 0;

static void heap_push(int dist, int node)
{
    if (heap_size >= MAX_EDGES + 1) {
        fprintf(stderr, "heap overflow\n");
        exit(1);
    }

    /* 맨 끝 자리에서 시작해 부모보다 작으면 위로 올린다 (sift-up) */
    int i = heap_size++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (heap[p].dist <= dist)
            break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i].dist = dist;
    heap[i].node = node;
}

static HeapNode heap_pop(void)
{
    HeapNode top = heap[0];
    HeapNode last = heap[--heap_size];

    /* 마지막 원소를 루트 자리에 놓고 아래로 내린다 (sift-down) */
    int i = 0;
    while (1) {
        int c = 2 * i + 1;
        if (c >= heap_size)
            break;
        if (c + 1 < heap_size && heap[c + 1].dist < heap[c].dist)
            c++;
        if (last.dist <= heap[c].dist)
            break;
        heap[i] = heap[c];
        i = c;
    }
    heap[i] = last;   /* heap_size가 0이 된 경우에도 heap[0]에 쓰므로 안전 */
    return top;
}

/* ---------------- 다익스트라 ---------------- */
static int dist[N];
static int prev_node[N];   /* prev_node[v]: 최단 경로에서 v 바로 앞 교차로 */

static void dijkstra(int start, int goal)
{
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev_node[i] = -1;
    }

    heap_size = 0;
    dist[start] = 0;
    heap_push(0, start);

    while (heap_size > 0) {
        HeapNode cur = heap_pop();
        int u = cur.node;

        /* decrease-key 대신 중복 삽입을 했으므로, 낡은 항목은 버린다 */
        if (cur.dist > dist[u])
            continue;

        /* 목표에 도착한 순간 거리가 확정되므로 더 볼 필요가 없다 */
        if (u == goal)
            break;

        for (int e = head[u]; e != -1; e = nxt[e]) {
            int v = to[e];
            int nd = cur.dist + wt[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev_node[v] = u;
                heap_push(nd, v);   /* 우선순위를 낮추는 대신 새로 넣는다 */
            }
        }
    }
}

/* ---------------- 경로 역추적과 출력 ---------------- */
static int path[N];

static void print_path(int start, int goal)
{
    if (dist[goal] == INF) {
        printf("경로가 없습니다.\n");
        return;
    }

    /* 도착점에서 prev_node를 따라 시작점까지 거꾸로 올라간다 */
    int len = 0;
    for (int v = goal; v != -1; v = prev_node[v])
        path[len++] = v;

    /* 거꾸로 쌓였으므로 뒤에서부터 출력하면 시작점 -> 도착점 순서가 된다 */
    printf("최단 이동 시간: %d\n", dist[goal]);
    printf("지나는 교차로 수: %d\n", len);
    for (int i = len - 1; i >= 0; i--) {
        int r = path[i] / COLS;
        int c = path[i] % COLS;
        printf("(%d, %d)", r, c);
        if (i > 0)
            printf(" -> ");
        if ((len - 1 - i) % 10 == 9)
            printf("\n");
    }
    printf("\n");
    (void)start;
}

int main(int argc, char *argv[])
{
    int sr = 0, sc = 0;               /* 기본 시작점: 왼쪽 위 */
    int gr = ROWS - 1, gc = COLS - 1; /* 기본 도착점: 오른쪽 아래 */
    unsigned int seed = 42;

    if (argc >= 5) {
        sr = atoi(argv[1]); sc = atoi(argv[2]);
        gr = atoi(argv[3]); gc = atoi(argv[4]);
    }
    if (argc >= 6)
        seed = (unsigned int)strtoul(argv[5], NULL, 10);

    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        gr < 0 || gr >= ROWS || gc < 0 || gc >= COLS) {
        fprintf(stderr, "좌표는 0 ~ %d 범위여야 합니다.\n", ROWS - 1);
        return 1;
    }

    build_city(seed);

    int start = sr * COLS + sc;
    int goal = gr * COLS + gc;

    dijkstra(start, goal);
    print_path(start, goal);
    return 0;
}
```

## 컴파일과 실행

```bash
gcc -O2 -o city city.c

# 기본값: (0,0)에서 (999,999)까지, 시드 42
./city

# 시작 행 열, 도착 행 열, 시드를 직접 지정
./city 10 20 900 870 7
```

출력은 대략 이런 형태입니다(숫자는 시드에 따라 달라집니다).

```
최단 이동 시간: ...
지나는 교차로 수: ...
(0, 0) -> (0, 1) -> (1, 1) -> ...
```

## 코드에서 짚어 둘 부분

1. **낡은 항목 건너뛰기**  
   `if (cur.dist > dist[u]) continue;` 이 한 줄이 decrease-key를 대신합니다. 같은 교차로가 힙에 거리 50, 거리 30으로 두 번 들어갔다면, 30짜리가 먼저 나와 처리되고 나중에 나온 50짜리는 `dist[u]`(30)보다 크므로 버려집니다.

2. **힙 크기**  
   어떤 교차로 u의 간선들은 u가 처음(유효하게) 꺼질 때 딱 한 번만 검사됩니다. 그래서 간선 하나가 힙 삽입을 일으키는 횟수는 최대 1번이고, 시작점 삽입까지 합쳐 `MAX_EDGES + 1`이면 충분합니다.

3. **오버플로 걱정 없음**  
   최단 거리는 아무리 길어도 "격자 끝에서 끝까지 1998칸 × 100" = 199,800 정도이므로 `int`로 충분합니다.

4. **메모리**  
   인접 리스트(`head`, `nxt`, `to`, `wt`)가 약 52MB, 힙이 약 32MB, `dist`/`prev_node`/`path`가 약 12MB로 합계 100MB 안팎입니다. 지역 배열로 선언하면 스택 오버플로가 나므로 반드시 전역(`static`)이나 `malloc`으로 잡아야 합니다.

5. **조기 종료**  
   도착점이 힙에서 (유효하게) 꺼지는 순간 그 거리는 확정이므로 바로 `break` 합니다. 모든 교차로까지의 거리가 필요하면 이 줄만 지우면 됩니다.

6. **인접 리스트 구현 방식**  
   교차로마다 `malloc`으로 노드를 만드는 연결 리스트 대신, 배열 네 개(`head`, `nxt`, `to`, `wt`)로 연결 리스트를 흉내 냈습니다. 100만 번의 작은 `malloc`을 피할 수 있어 빠르고 메모리 해제도 신경 쓸 필요가 없습니다.
