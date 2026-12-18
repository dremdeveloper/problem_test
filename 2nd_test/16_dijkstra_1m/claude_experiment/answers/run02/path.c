/* 바둑판 도시의 최단 경로.
 *   ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [array]
 * 마지막에 array를 붙이면 최소 힙 대신 배열을 훑어 최솟값을 찾는다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INF 0x3fffffffffffffffLL

typedef long long ll;

static void die(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void *alloc_array(size_t count, size_t size)
{
    void *p = calloc(count ? count : 1, size);

    if (p == NULL)
        die("메모리 부족");
    return p;
}

/* ---------- 그래프(인접 리스트) ---------- */
static int side, vcount;
static int ecount;       /* 양방향 도로 수 */
static int *head_;       /* 정점마다 첫 간선 번호, 없으면 -1 */
static int *next_, *to_, *weight_; /* 간선 e의 반대 방향은 e ^ 1 */

static int read_int(FILE *fp, int *out)
{
    int c = getc(fp), x = 0;

    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = getc(fp);
    if (c < '0' || c > '9')
        return 0;
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = getc(fp);
    }
    *out = x;
    return 1;
}

static void add_arc(int e, int from, int to, int w)
{
    to_[e] = to;
    weight_[e] = w;
    next_[e] = head_[from];
    head_[from] = e;
}

static void load_city(const char *name)
{
    FILE *fp = fopen(name, "r");
    int i;

    if (fp == NULL)
        die("도시 파일을 열 수 없습니다.");
    if (!read_int(fp, &side) || !read_int(fp, &vcount) || !read_int(fp, &ecount))
        die("도시 파일의 첫 줄이 잘못되었습니다.");
    if (side <= 0 || (ll)side * side != vcount)
        die("한 변과 교차로 수가 맞지 않습니다.");

    head_ = alloc_array((size_t)vcount, sizeof *head_);
    next_ = alloc_array((size_t)ecount * 2, sizeof *next_);
    to_ = alloc_array((size_t)ecount * 2, sizeof *to_);
    weight_ = alloc_array((size_t)ecount * 2, sizeof *weight_);
    for (i = 0; i < vcount; i++)
        head_[i] = -1;

    for (i = 0; i < ecount; i++) {
        int a, b, w;

        if (!read_int(fp, &a) || !read_int(fp, &b) || !read_int(fp, &w))
            die("도로 줄이 모자랍니다.");
        if (a >= vcount || b >= vcount)
            die("교차로 번호가 범위를 벗어났습니다.");
        add_arc(2 * i, a, b, w);
        add_arc(2 * i + 1, b, a, w);
    }
    fclose(fp);
}

/* ---------- 최소 힙 ---------- */
typedef struct {
    ll d;
    int v;
} Item;

static Item *heap;
static size_t heap_size, heap_cap;

static void heap_push(ll d, int v)
{
    size_t i;

    if (heap_size == heap_cap) {
        size_t cap = heap_cap ? heap_cap * 2 : 1024;
        Item *p = realloc(heap, cap * sizeof *p);

        if (p == NULL)
            die("메모리 부족");
        heap = p;
        heap_cap = cap;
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
    heap[i] = last;
    return top;
}

/* ---------- 다익스트라 ---------- */
static ll *dist;
static int *via;            /* 이 정점에 들어온 간선 번호, 출발점은 -1 */
static unsigned char *done; /* 거리가 확정되었는가 */

static void relax(int u, int use_heap)
{
    int e;

    for (e = head_[u]; e != -1; e = next_[e]) {
        int v = to_[e];
        ll nd = dist[u] + weight_[e];

        if (!done[v] && nd < dist[v]) {
            dist[v] = nd;
            via[v] = e;
            if (use_heap)
                heap_push(nd, v);
        }
    }
}

static void run_heap(int s, int t)
{
    ll popped = 0, stale = 0, settled = 0;

    dist[s] = 0;
    heap_push(0, s);
    while (heap_size > 0) {
        Item it = heap_pop();

        popped++;
        if (done[it.v]) { /* 이미 확정된 정점의 낡은 항목은 건너뛴다. */
            stale++;
            continue;
        }
        done[it.v] = 1;
        settled++;
        if (it.v == t)
            break;
        relax(it.v, 1);
    }
    fprintf(stderr, "꺼낸 항목 %lld, 낡은 항목 %lld (%.1f%%), 확정 %lld\n",
            popped, stale, 100.0 * (double)stale / (double)popped, settled);
}

static void run_array(int s, int t)
{
    dist[s] = 0;
    for (;;) {
        int v, best = -1;

        for (v = 0; v < vcount; v++)
            if (!done[v] && dist[v] < INF && (best < 0 || dist[v] < dist[best]))
                best = v;
        if (best < 0)
            break;
        done[best] = 1;
        if (best == t)
            break;
        relax(best, 0);
    }
}

/* 모든 도로에서 양방향으로 d(v) <= d(u) + w인지 검사한다.
   확정되지 않은 정점의 거리는 도착점의 거리로 둔다. */
static void check_distances(int s, int t)
{
    int e;

    if (dist[s] != 0)
        die("검사 실패: 출발점의 거리가 0이 아닙니다.");
    for (e = 0; e < 2 * ecount; e++) {
        int v = to_[e], u = to_[e ^ 1];
        ll du = done[u] ? dist[u] : dist[t];
        ll dv = done[v] ? dist[v] : dist[t];

        if (dv > du + weight_[e])
            die("검사 실패: 더 짧아질 수 있는 도로가 있습니다.");
    }
}

static void write_path(const char *name, int s, int t)
{
    int *path = alloc_array((size_t)vcount, sizeof *path);
    int count = 0, v = t;
    ll sum = 0;
    FILE *fp;

    path[count++] = v;
    while (v != s) {
        sum += weight_[via[v]];
        v = to_[via[v] ^ 1];
        path[count++] = v;
    }
    if (sum != dist[t])
        die("검사 실패: 경로의 합이 최단 시간과 다릅니다.");

    fp = fopen(name, "w");
    if (fp == NULL)
        die("경로 파일을 쓸 수 없습니다.");
    while (count > 0) {
        v = path[--count];
        fprintf(fp, "%d %d\n", v / side, v % side);
    }
    if (fclose(fp) != 0)
        die("경로 파일을 쓰지 못했습니다.");
    free(path);
}

int main(int argc, char **argv)
{
    int r1, c1, r2, c2, s, t, i;

    if (argc < 7)
        die("사용법: path 도시파일 출발행 출발열 도착행 도착열 경로파일 [array]");
    load_city(argv[1]);
    r1 = atoi(argv[2]);
    c1 = atoi(argv[3]);
    r2 = atoi(argv[4]);
    c2 = atoi(argv[5]);
    if (r1 < 0 || r1 >= side || c1 < 0 || c1 >= side ||
        r2 < 0 || r2 >= side || c2 < 0 || c2 >= side)
        die("행이나 열이 도시를 벗어났습니다.");
    s = r1 * side + c1;
    t = r2 * side + c2;

    dist = alloc_array((size_t)vcount, sizeof *dist);
    via = alloc_array((size_t)vcount, sizeof *via);
    done = alloc_array((size_t)vcount, sizeof *done);
    for (i = 0; i < vcount; i++) {
        dist[i] = INF;
        via[i] = -1;
    }

    if (argc > 7 && strcmp(argv[7], "array") == 0)
        run_array(s, t);
    else
        run_heap(s, t);

    if (!done[t])
        die("도착점에 갈 수 없습니다.");
    check_distances(s, t);
    write_path(argv[6], s, t);
    printf("%lld\n", dist[t]);

    free(heap);
    free(dist);
    free(via);
    free(done);
    free(head_);
    free(next_);
    free(to_);
    free(weight_);
    return 0;
}
