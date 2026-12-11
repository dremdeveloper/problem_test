1000×1000 바둑판 도시(교차로 100만 개)에서 다익스트라로 최단 경로를 구하는 C 코드입니다. 조건에 맞춰 이렇게 만들었습니다.

- 그래프는 **인접 리스트**로 저장합니다. 포인터로 노드를 하나씩 `malloc`하면 100만 개 규모에서 느리고 메모리도 많이 쓰기 때문에, `head[]`와 간선 배열(`to`, `w`, `next`)로 만든 배열 기반 인접 리스트를 씁니다.
- 우선순위 큐는 **배열 기반 최소 힙**이고, 연산은 `heapPush`(삽입)와 `heapPop`(최솟값 꺼내기) 두 개뿐입니다.
- decrease-key가 없기 때문에 **지연 삭제(lazy deletion)** 방식을 씁니다. 거리가 줄어들 때마다 (새 거리, 교차로)를 힙에 그냥 하나 더 넣고, 꺼냈을 때 그 값이 `dist[]`에 기록된 값보다 크면 이미 더 짧은 경로로 처리된 낡은 항목이므로 버립니다.
- `prev[]` 배열에 "어느 교차로에서 왔는지"를 기록해 두었다가, 도착점에서 출발점까지 거꾸로 따라가며 경로를 복원합니다.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define ROWS 1000
#define COLS 1000
#define N    (ROWS * COLS)              /* 교차로 수: 1,000,000 */
#define INF  INT_MAX

/* ---------------- 인접 리스트 (배열 기반) ---------------- */
typedef struct {
    int to;     /* 도착 교차로 */
    int w;      /* 이동 시간 (1~100) */
    int next;   /* 같은 출발점을 가진 다음 간선의 인덱스, 없으면 -1 */
} Edge;

static int  *head;        /* head[u]: u에서 나가는 첫 간선 인덱스 */
static Edge *edges;
static int   edgeCount = 0;

static void addEdge(int u, int v, int w)
{
    edges[edgeCount].to = v;
    edges[edgeCount].w = w;
    edges[edgeCount].next = head[u];
    head[u] = edgeCount++;
}

/* ---------------- 배열 기반 최소 힙 ---------------- */
typedef struct {
    int dist;   /* 우선순위: 출발점부터의 거리 */
    int node;   /* 교차로 번호 */
} HeapNode;

typedef struct {
    HeapNode *data;
    int size;
    int capacity;
} MinHeap;

static void heapPush(MinHeap *h, int dist, int node)
{
    if (h->size >= h->capacity) {
        fprintf(stderr, "힙 용량 초과\n");
        exit(1);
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

static HeapNode heapPop(MinHeap *h)
{
    HeapNode top = h->data[0];
    HeapNode last = h->data[--h->size];

    if (h->size == 0) return top;

    /* 마지막 원소를 루트 자리에서 아래로 내림 (sift-down) */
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
    h->data[i] = last;
    return top;
}

/* ---------------- 다익스트라 ---------------- */
static void dijkstra(int start, int goal, int *dist, int *prev, MinHeap *h)
{
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[start] = 0;
    h->size = 0;
    heapPush(h, 0, start);

    while (h->size > 0) {
        HeapNode cur = heapPop(h);
        int u = cur.node;

        /* 낡은 항목: 이미 더 짧은 거리로 처리된 교차로 */
        if (cur.dist > dist[u]) continue;

        /* 도착점이 확정되면 더 볼 필요 없음 */
        if (u == goal) break;

        for (int e = head[u]; e != -1; e = edges[e].next) {
            int v = edges[e].to;
            int nd = dist[u] + edges[e].w;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heapPush(h, nd, v);   /* decrease-key 대신 새로 삽입 */
            }
        }
    }
}

/* ---------------- 도시(격자) 만들기 ---------------- */
static void buildGrid(unsigned int seed)
{
    srand(seed);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int u = r * COLS + c;
            if (c + 1 < COLS) {                 /* 오른쪽 도로 */
                int v = u + 1;
                int w = rand() % 100 + 1;       /* 1~100 */
                addEdge(u, v, w);
                addEdge(v, u, w);
            }
            if (r + 1 < ROWS) {                 /* 아래쪽 도로 */
                int v = u + COLS;
                int w = rand() % 100 + 1;
                addEdge(u, v, w);
                addEdge(v, u, w);
            }
        }
    }
}

int main(void)
{
    /* 양방향 도로이므로 방향 간선은 도로 수의 2배
       가로 도로: ROWS*(COLS-1), 세로 도로: (ROWS-1)*COLS */
    int maxEdges = 2 * (ROWS * (COLS - 1) + (ROWS - 1) * COLS);   /* 3,996,000 */

    head  = (int *)malloc(sizeof(int) * N);
    edges = (Edge *)malloc(sizeof(Edge) * maxEdges);
    int *dist = (int *)malloc(sizeof(int) * N);
    int *prev = (int *)malloc(sizeof(int) * N);
    int *path = (int *)malloc(sizeof(int) * N);

    /* 지연 삭제 방식에서 push는 "거리 갱신 성공" 때만 일어나고,
       각 교차로는 한 번만 확정·처리되므로 push 횟수는 간선 수 + 1을 넘지 않음 */
    MinHeap heap;
    heap.capacity = maxEdges + 1;
    heap.size = 0;
    heap.data = (HeapNode *)malloc(sizeof(HeapNode) * heap.capacity);

    if (!head || !edges || !dist || !prev || !path || !heap.data) {
        fprintf(stderr, "메모리 할당 실패\n");
        return 1;
    }

    for (int i = 0; i < N; i++) head[i] = -1;
    buildGrid(12345);

    int sr, sc, gr, gc;
    printf("출발 (행 열)과 도착 (행 열)을 입력하세요 (0~999): ");
    if (scanf("%d %d %d %d", &sr, &sc, &gr, &gc) != 4) return 1;
    if (sr < 0 || sr >= ROWS || sc < 0 || sc >= COLS ||
        gr < 0 || gr >= ROWS || gc < 0 || gc >= COLS) {
        fprintf(stderr, "좌표 범위를 벗어났습니다\n");
        return 1;
    }

    int start = sr * COLS + sc;
    int goal  = gr * COLS + gc;

    dijkstra(start, goal, dist, prev, &heap);

    if (dist[goal] == INF) {
        printf("도달할 수 없습니다\n");
    } else {
        /* 도착점에서 prev를 따라 출발점까지 거꾸로 이동 */
        int len = 0;
        for (int v = goal; v != -1; v = prev[v])
            path[len++] = v;

        printf("최단 이동 시간: %d\n", dist[goal]);
        printf("지나는 교차로 수: %d\n", len);
        printf("경로 (행, 열):\n");
        for (int i = len - 1; i >= 0; i--) {   /* 뒤집어서 출발 -> 도착 순으로 출력 */
            printf("(%d, %d)", path[i] / COLS, path[i] % COLS);
            if (i > 0) printf(" -> ");
        }
        printf("\n");
    }

    free(head);
    free(edges);
    free(dist);
    free(prev);
    free(path);
    free(heap.data);
    return 0;
}
```

## 실행 예

```
출발 (행 열)과 도착 (행 열)을 입력하세요 (0~999): 0 0 999 999
최단 이동 시간: ...
지나는 교차로 수: ...
경로 (행, 열):
(0, 0) -> (0, 1) -> (1, 1) -> ... -> (999, 999)
```

(가중치는 `srand(12345)`로 만든 난수라서 실제 숫자는 환경의 `rand()` 구현에 따라 달라집니다.)

## 짚어 둘 점

**1. 큰 배열은 반드시 `malloc`으로**
교차로 100만 개, 방향 간선 약 400만 개라서 `int dist[1000000];` 같은 지역 배열을 `main` 안에 선언하면 스택 오버플로로 바로 죽습니다. 전역 배열이나 `malloc`을 써야 하고, 위 코드는 전부 `malloc`으로 잡았습니다. 대략 메모리 사용량은 이렇습니다.

| 배열 | 크기 |
|---|---|
| `edges` (12바이트 × 약 400만) | 약 48MB |
| `heap.data` (8바이트 × 약 400만) | 약 32MB |
| `head`, `dist`, `prev`, `path` (각 4MB) | 약 16MB |

합쳐서 100MB 안쪽입니다.

**2. 힙 크기를 왜 "간선 수 + 1"로 잡았나**
decrease-key가 없으면 한 교차로가 힙에 여러 번 들어갈 수 있어서 힙 크기를 교차로 수(N)로 잡으면 모자랄 수 있습니다. 대신 push는 `nd < dist[v]`로 거리가 실제로 줄었을 때만 일어나고, 각 교차로 u는 `cur.dist > dist[u]` 검사 덕분에 딱 한 번만 처리되므로 u에서 나가는 간선 하나당 push는 최대 한 번입니다. 그래서 전체 push 횟수는 "방향 간선 수 + 출발점 1개"를 넘지 않습니다. 실제로는 이보다 훨씬 적게 쓰입니다.

**3. 거리 자료형**
가장 먼 두 교차로라도 최단 경로는 (999+999)개 도로 × 최대 100 = 199,800 이하라서 `int`로 충분합니다. 가중치 범위를 크게 늘리거나 도시를 키우면 `long long`으로 바꾸세요.

**4. 시간 복잡도**
지연 삭제 방식은 힙에 최대 E개가 들어가므로 O(E log E)입니다. log E와 log V는 상수 배 차이(E ≤ V²이면 log E ≤ 2 log V)라서 decrease-key를 쓰는 O(E log V)와 사실상 같은 수준이고, 이 크기(V=100만, E=400만)면 보통 1초 안팎에 끝납니다.

**5. 도착점에서 멈추기**
두 교차로 사이 경로만 필요하므로 도착점이 힙에서 꺼내지는 순간(= 최단 거리가 확정된 순간) 반복을 멈춥니다. 모든 교차로까지의 거리가 필요하면 `if (u == goal) break;` 줄을 지우면 됩니다.

**6. 실제 지도 데이터를 쓰고 싶다면**
`buildGrid`는 테스트용으로 난수 가중치를 만드는 함수입니다. 실제 이동 시간 데이터가 있다면 이 함수만 파일에서 읽어 `addEdge(u, v, w)`를 호출하도록 바꾸면 되고, 나머지 힙과 다익스트라 코드는 그대로 쓸 수 있습니다. 일방통행 도로라면 `addEdge`를 한 방향만 호출하면 됩니다.
