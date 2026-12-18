/* 바둑판 도시의 최단 경로
 *   ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [방식]
 * 방식(생략하면 heap)
 *   heap      최소 힙 다익스트라. 낡은 항목은 건너뛴다.
 *   noskip    낡은 항목을 꺼내도 이웃을 다시 살핀다(비교용).
 *   array     배열을 훑어 최솟값을 찾는 다익스트라(작은 도시용).
 *   astar=X   A*. 추정값 = 남은 칸 수 * X (예: astar=1, astar=50, astar=1.5)
 * 표준 출력에는 최단 시간만, 측정값은 표준 오류에 출력한다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INF 0x3fffffffffffffffLL
#define SCALE 100               /* 추정값의 소수 둘째 자리까지 정수로 다룬다 */

typedef long long ll;

static void die(const char *msg)
{
    fprintf(stderr, "오류: %s\n", msg);
    exit(1);
}

static void *alloc(size_t n, size_t size)
{
    void *p = malloc((n ? n : 1) * size);
    if (p == NULL)
        die("메모리 부족");
    return p;
}

/* ---------- 빠른 정수 입력 ---------- */
static char buf[1 << 16];
static size_t buf_len, buf_pos;

static int next_char(FILE *fp)
{
    if (buf_pos == buf_len) {
        buf_len = fread(buf, 1, sizeof buf, fp);
        buf_pos = 0;
        if (buf_len == 0)
            return EOF;
    }
    return (unsigned char)buf[buf_pos++];
}

static int read_int(FILE *fp)
{
    int c = next_char(fp), x = 0;
    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = next_char(fp);
    if (c < '0' || c > '9')
        die("도시 파일의 형식이 잘못되었습니다.");
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = next_char(fp);
    }
    return x;
}

/* ---------- 인접 리스트 ---------- */
static int side, vcount, ecount;
static int *first, *next_edge, *to, *cost;

static void load_city(const char *name)
{
    FILE *fp = fopen(name, "rb");
    int i, e = 0;

    if (fp == NULL)
        die("도시 파일을 열 수 없습니다.");
    side = read_int(fp);
    vcount = read_int(fp);
    ecount = read_int(fp);
    if (side <= 0 || (ll)side * side != vcount)
        die("교차로 수가 한 변의 제곱이 아닙니다.");
    first = alloc(vcount, sizeof *first);
    next_edge = alloc(2 * (size_t)ecount, sizeof *next_edge);
    to = alloc(2 * (size_t)ecount, sizeof *to);
    cost = alloc(2 * (size_t)ecount, sizeof *cost);
    for (i = 0; i < vcount; i++)
        first[i] = -1;
    for (i = 0; i < ecount; i++) {
        int a = read_int(fp), b = read_int(fp), w = read_int(fp);
        if (a >= vcount || b >= vcount)
            die("교차로 번호가 범위를 벗어났습니다.");
        to[e] = b; cost[e] = w; next_edge[e] = first[a]; first[a] = e++;
        to[e] = a; cost[e] = w; next_edge[e] = first[b]; first[b] = e++;
    }
    fclose(fp);
}

/* ---------- 최소 힙 ---------- */
typedef struct {
    ll key;
    int v;
} Item;

static Item *heap;
static size_t heap_size, heap_cap;

static void heap_push(ll key, int v)
{
    size_t i;

    if (heap_size + 1 >= heap_cap) {
        heap_cap = heap_cap ? heap_cap * 2 : 1024;
        heap = realloc(heap, heap_cap * sizeof *heap);
        if (heap == NULL)
            die("메모리 부족");
    }
    i = ++heap_size;            /* 1번 칸부터 쓴다 */
    while (i > 1 && heap[i / 2].key > key) {
        heap[i] = heap[i / 2];
        i /= 2;
    }
    heap[i].key = key;
    heap[i].v = v;
}

static Item heap_pop(void)
{
    Item top = heap[1], last = heap[heap_size--];
    size_t i = 1, child;

    while ((child = i * 2) <= heap_size) {
        if (child < heap_size && heap[child + 1].key < heap[child].key)
            child++;
        if (heap[child].key >= last.key)
            break;
        heap[i] = heap[child];
        i = child;
    }
    heap[i] = last;
    return top;
}

/* ---------- 탐색 ---------- */
static ll *dist;
static int *prev_;
static unsigned char *done;
static ll popped, stale, scanned, settled;

static ll estimate(int v, int t, ll per_cell)
{
    int dr = abs(v / side - t / side), dc = abs(v % side - t % side);
    return per_cell * (dr + dc);
}

static void search_heap(int s, int t, int skip, ll per_cell)
{
    heap_push(estimate(s, t, per_cell), s);
    while (heap_size > 0) {
        int u = heap_pop().v, e;
        popped++;
        if (done[u]) {          /* 이미 확정된 정점의 낡은 항목 */
            stale++;
            if (skip)
                continue;
        } else {
            done[u] = 1;
            settled++;
            if (u == t)
                return;
        }
        for (e = first[u]; e >= 0; e = next_edge[e]) {
            int v = to[e];
            ll nd = dist[u] + cost[e];
            scanned++;
            if (!done[v] && nd < dist[v]) {
                dist[v] = nd;
                prev_[v] = u;
                heap_push(nd * SCALE + estimate(v, t, per_cell), v);
            }
        }
    }
}

static void search_array(int t)
{
    for (;;) {
        int u = -1, v, e;
        ll best = INF;
        for (v = 0; v < vcount; v++)
            if (!done[v] && dist[v] < best) {
                best = dist[v];
                u = v;
            }
        if (u < 0)
            return;
        done[u] = 1;
        settled++;
        if (u == t)
            return;
        for (e = first[u]; e >= 0; e = next_edge[e]) {
            scanned++;
            if (!done[to[e]] && dist[u] + cost[e] < dist[to[e]]) {
                dist[to[e]] = dist[u] + cost[e];
                prev_[to[e]] = u;
            }
        }
    }
}

/* 도착점에서 일찍 멈췄으므로 미확정 정점은 도착점의 거리로 두고 검사한다. */
static void check_distances(int s, int t)
{
    int u, e;

    if (dist[s] != 0)
        die("출발점의 거리가 0이 아닙니다.");
    for (u = 0; u < vcount; u++) {
        ll du = done[u] ? dist[u] : dist[t];
        for (e = first[u]; e >= 0; e = next_edge[e]) {
            ll dv = done[to[e]] ? dist[to[e]] : dist[t];
            if (dv > du + cost[e])
                die("d(v) <= d(u) + w(u,v)를 어긴 도로가 있습니다.");
        }
    }
}

int main(int argc, char **argv)
{
    const char *mode;
    int sr, sc, tr, tc, s, t, v, i, e, length = 0;
    int *path;
    ll per_cell = 0, sum = 0;
    clock_t begin;
    double seconds;
    FILE *out;

    if (argc < 7) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 "
                        "경로파일 [heap|noskip|array|astar=X]\n", argv[0]);
        return 1;
    }
    mode = argc > 7 ? argv[7] : "heap";
    load_city(argv[1]);
    sr = atoi(argv[2]); sc = atoi(argv[3]);
    tr = atoi(argv[4]); tc = atoi(argv[5]);
    if (sr < 0 || sr >= side || sc < 0 || sc >= side ||
        tr < 0 || tr >= side || tc < 0 || tc >= side)
        die("출발점이나 도착점이 도시 밖입니다.");
    s = sr * side + sc;
    t = tr * side + tc;

    dist = alloc(vcount, sizeof *dist);
    prev_ = alloc(vcount, sizeof *prev_);
    done = alloc(vcount, sizeof *done);
    memset(done, 0, vcount);
    for (v = 0; v < vcount; v++) {
        dist[v] = INF;
        prev_[v] = -1;
    }
    dist[s] = 0;

    begin = clock();
    if (strcmp(mode, "array") == 0) {
        search_array(t);
    } else if (strcmp(mode, "noskip") == 0) {
        search_heap(s, t, 0, 0);
    } else if (strncmp(mode, "astar=", 6) == 0) {
        per_cell = (ll)(atof(mode + 6) * SCALE + 0.5);
        search_heap(s, t, 1, per_cell);
    } else if (strcmp(mode, "heap") == 0) {
        search_heap(s, t, 1, 0);
    } else {
        die("모르는 방식입니다.");
    }
    seconds = (double)(clock() - begin) / CLOCKS_PER_SEC;

    if (!done[t])
        die("도착점에 갈 수 없습니다.");
    if (per_cell == 0)
        check_distances(s, t);

    /* 이전 정점을 거꾸로 따라가 경로를 복원하고 도로 시간을 다시 더한다. */
    path = alloc(vcount, sizeof *path);
    for (v = t; v != -1; v = prev_[v])
        path[length++] = v;
    if (path[length - 1] != s)
        die("경로가 출발점에서 시작하지 않습니다.");
    for (i = length - 1; i > 0; i--) {
        int best = -1;
        for (e = first[path[i]]; e >= 0; e = next_edge[e])
            if (to[e] == path[i - 1] && (best < 0 || cost[e] < best))
                best = cost[e];
        if (best < 0)
            die("경로에 없는 도로가 있습니다.");
        sum += best;
    }
    if (sum != dist[t])
        die("경로의 시간 합이 도착점의 거리와 다릅니다.");

    out = fopen(argv[6], "w");
    if (out == NULL)
        die("경로 파일을 만들 수 없습니다.");
    for (i = length - 1; i >= 0; i--)
        fprintf(out, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(out) != 0)
        die("경로 파일을 쓰지 못했습니다.");

    printf("%lld\n", dist[t]);
    fprintf(stderr, "방식 %s, 탐색 %.3f초, 확정 %lld, 이웃 살핌 %lld\n",
            mode, seconds, settled, scanned);
    if (popped > 0)
        fprintf(stderr, "꺼낸 항목 %lld, 낡은 항목 %lld (%.1f%%)\n",
                popped, stale, 100.0 * (double)stale / (double)popped);
    return 0;
}
