/*
 * ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [stat|array]
 *   stat : 꺼낸 항목과 낡은 항목의 수를 표준 오류에 출력
 *   array: 최소 힙 대신 배열을 훑어 최솟값을 찾는 방식으로 실행(작은 도시 대조용)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct { int to, w; } Edge;
typedef struct { int d, v; } Item;

static int side, n, m;
static int *start;              /* v의 이웃은 adj[start[v]] ~ adj[start[v+1]-1] */
static Edge *adj;
static int *dist, *prev_v;
static unsigned char *done;

static Item *heap;
static size_t heap_size, heap_cap;
static long long popped, stale, scanned, settled;

static void die(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void *xmalloc(size_t size)
{
    void *p = malloc(size ? size : 1);

    if (!p)
        die("메모리가 부족합니다.");
    return p;
}

static int read_int(FILE *f)
{
    int c = getc(f), x = 0;

    while (c != EOF && (c < '0' || c > '9'))
        c = getc(f);
    if (c == EOF)
        die("도시 파일이 중간에 끝났습니다.");
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = getc(f);
    }
    return x;
}

static void load_city(const char *name)
{
    FILE *f = fopen(name, "r");
    int *ea, *eb, *ew, *pos, i;

    if (!f)
        die("도시 파일을 열 수 없습니다.");
    setvbuf(f, NULL, _IOFBF, 1 << 20);
    side = read_int(f);
    n = read_int(f);
    m = read_int(f);
    if (side <= 0 || n <= 0)
        die("도시 파일의 첫 줄이 잘못됐습니다.");

    ea = xmalloc(sizeof(int) * (size_t)m);
    eb = xmalloc(sizeof(int) * (size_t)m);
    ew = xmalloc(sizeof(int) * (size_t)m);
    start = calloc((size_t)n + 1, sizeof(int));
    if (!start)
        die("메모리가 부족합니다.");
    for (i = 0; i < m; i++) {
        ea[i] = read_int(f);
        eb[i] = read_int(f);
        ew[i] = read_int(f);
        if (ea[i] >= n || eb[i] >= n)
            die("교차로 번호가 범위를 벗어났습니다.");
        start[ea[i] + 1]++;
        start[eb[i] + 1]++;
    }
    fclose(f);

    for (i = 0; i < n; i++)
        start[i + 1] += start[i];
    adj = xmalloc(sizeof(Edge) * 2 * (size_t)m);
    pos = xmalloc(sizeof(int) * (size_t)n);
    memcpy(pos, start, sizeof(int) * (size_t)n);
    for (i = 0; i < m; i++) {
        Edge e;
        e.w = ew[i];
        e.to = eb[i];
        adj[pos[ea[i]]++] = e;
        e.to = ea[i];
        adj[pos[eb[i]]++] = e;
    }
    free(pos);
    free(ea);
    free(eb);
    free(ew);
}

static void heap_push(int d, int v)
{
    size_t i;

    if (heap_size == heap_cap) {
        Item *p;
        heap_cap = heap_cap ? heap_cap * 2 : 1024;
        p = realloc(heap, heap_cap * sizeof(Item));
        if (!p)
            die("메모리가 부족합니다.");
        heap = p;
    }
    i = heap_size++;
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (heap[parent].d <= d)
            break;
        heap[i] = heap[parent];
        i = parent;
    }
    heap[i].d = d;
    heap[i].v = v;
}

static Item heap_pop(void)
{
    Item top = heap[0], last = heap[--heap_size];
    size_t i = 0;

    for (;;) {
        size_t c = 2 * i + 1;
        if (c >= heap_size)
            break;
        if (c + 1 < heap_size && heap[c + 1].d < heap[c].d)
            c++;
        if (heap[c].d >= last.d)
            break;
        heap[i] = heap[c];
        i = c;
    }
    heap[i] = last;             /* 비었으면 heap[0]에 쓰지만 쓰이지 않는다 */
    return top;
}

static void relax(int u, int use_heap)
{
    int i;

    for (i = start[u]; i < start[u + 1]; i++) {
        int v = adj[i].to, nd = dist[u] + adj[i].w;

        scanned++;
        if (!done[v] && nd < dist[v]) {
            dist[v] = nd;
            prev_v[v] = u;
            if (use_heap)
                heap_push(nd, v);
        }
    }
}

static void dijkstra_heap(int s, int t)
{
    dist[s] = 0;
    heap_push(0, s);
    while (heap_size > 0) {
        Item it = heap_pop();

        popped++;
        if (done[it.v]) {       /* 이미 확정된 정점의 낡은 항목은 건너뛴다 */
            stale++;
            continue;
        }
        done[it.v] = 1;
        settled++;
        if (it.v == t)
            return;
        relax(it.v, 1);
    }
}

static void dijkstra_array(int s, int t)
{
    dist[s] = 0;
    for (;;) {
        int u = -1, v;

        for (v = 0; v < n; v++)
            if (!done[v] && dist[v] != INT_MAX && (u < 0 || dist[v] < dist[u]))
                u = v;
        if (u < 0)
            return;
        done[u] = 1;
        settled++;
        if (u == t)
            return;
        relax(u, 0);
    }
}

/* 도착점에서 멈췄으므로 미확정 정점의 거리는 도착점의 거리로 두고 검사한다. */
static void verify(int s, int t)
{
    int u, i;

    if (dist[s] != 0)
        die("검사 실패: 출발점의 거리가 0이 아닙니다.");
    for (u = 0; u < n; u++) {
        int du = done[u] ? dist[u] : dist[t];
        for (i = start[u]; i < start[u + 1]; i++) {
            int v = adj[i].to;
            int dv = done[v] ? dist[v] : dist[t];
            if (dv > du + adj[i].w)
                die("검사 실패: 더 줄일 수 있는 거리가 있습니다.");
        }
    }
}

static void write_path(const char *name, int s, int t)
{
    int len = 0, v, i, sum = 0, *path;
    FILE *f;

    for (v = t; v != -1; v = prev_v[v])
        len++;
    path = xmalloc(sizeof(int) * (size_t)len);
    i = len;
    for (v = t; v != -1; v = prev_v[v])
        path[--i] = v;
    if (path[0] != s)
        die("검사 실패: 경로가 출발점에서 시작하지 않습니다.");

    for (i = 0; i + 1 < len; i++) {
        int e, best = INT_MAX;
        for (e = start[path[i]]; e < start[path[i] + 1]; e++)
            if (adj[e].to == path[i + 1] && adj[e].w < best)
                best = adj[e].w;
        if (best == INT_MAX)
            die("검사 실패: 경로에 없는 도로가 있습니다.");
        sum += best;
    }
    if (sum != dist[t])
        die("검사 실패: 경로의 시간 합이 최단 시간과 다릅니다.");

    f = fopen(name, "w");
    if (!f)
        die("경로 파일을 만들 수 없습니다.");
    for (i = 0; i < len; i++)
        fprintf(f, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(f) != 0)
        die("경로 파일을 쓰지 못했습니다.");
    free(path);
}

int main(int argc, char **argv)
{
    int sr, sc, tr, tc, s, t, i;
    const char *mode = argc > 7 ? argv[7] : "";

    if (argc < 7) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 경로파일 [stat|array]\n",
                argv[0]);
        return 1;
    }
    load_city(argv[1]);
    sr = atoi(argv[2]);
    sc = atoi(argv[3]);
    tr = atoi(argv[4]);
    tc = atoi(argv[5]);
    if (sr < 0 || sc < 0 || tr < 0 || tc < 0 ||
        sr >= side || sc >= side || tr >= side || tc >= side)
        die("좌표가 도시를 벗어났습니다.");
    s = sr * side + sc;
    t = tr * side + tc;
    if (s >= n || t >= n)
        die("좌표가 도시를 벗어났습니다.");

    dist = xmalloc(sizeof(int) * (size_t)n);
    prev_v = xmalloc(sizeof(int) * (size_t)n);
    done = calloc((size_t)n, 1);
    if (!done)
        die("메모리가 부족합니다.");
    for (i = 0; i < n; i++) {
        dist[i] = INT_MAX;
        prev_v[i] = -1;
    }

    if (strcmp(mode, "array") == 0)
        dijkstra_array(s, t);
    else
        dijkstra_heap(s, t);
    if (!done[t])
        die("도착점에 갈 수 없습니다.");

    verify(s, t);
    write_path(argv[6], s, t);
    printf("%d\n", dist[t]);
    if (mode[0])
        fprintf(stderr, "확정 %lld, 꺼냄 %lld, 낡은 항목 %lld (%.1f%%), 이웃 확인 %lld\n",
                settled, popped, stale,
                popped ? 100.0 * (double)stale / (double)popped : 0.0, scanned);

    free(heap);
    free(done);
    free(prev_v);
    free(dist);
    free(adj);
    free(start);
    return 0;
}
