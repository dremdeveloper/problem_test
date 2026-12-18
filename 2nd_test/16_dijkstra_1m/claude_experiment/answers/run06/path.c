#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* 사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [heap|array]
 * 마지막 인자를 주면 그 방식으로 풀고 통계를 표준 오류로 출력한다. */

typedef struct {
    int d; /* 출발점에서의 거리 */
    int v; /* 정점 번호 */
} Item;

typedef struct {
    Item *a;
    size_t size;
} Heap;

/* 인접 리스트: 정점 v의 이웃은 to[start[v]] ~ to[start[v + 1] - 1] */
static int side, vertex_count, edge_count;
static int *start_idx, *to, *weight;

static int *dist, *prev_v;
static unsigned char *done;
static long long popped, stale, scanned, settled;

static void die(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n, size_t size)
{
    void *p = malloc((n ? n : 1) * size);

    if (p == NULL)
        die("메모리 부족");
    return p;
}

/* ---- 빠른 정수 입력 ---- */
static char io_buf[1 << 16];
static size_t io_pos, io_len;

static int next_char(FILE *fp)
{
    if (io_pos == io_len) {
        io_len = fread(io_buf, 1, sizeof io_buf, fp);
        io_pos = 0;
        if (io_len == 0)
            return EOF;
    }
    return (unsigned char)io_buf[io_pos++];
}

static int read_int(FILE *fp)
{
    int c = next_char(fp);
    long long x = 0;

    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = next_char(fp);
    if (c < '0' || c > '9')
        die("도시파일 형식 오류");
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        if (x > INT_MAX)
            die("도시파일의 수가 너무 큼");
        c = next_char(fp);
    }
    return (int)x;
}

static void load_city(const char *name)
{
    FILE *fp = fopen(name, "rb");
    int *ea, *eb, *ew, *fill;
    int i;

    if (fp == NULL)
        die("도시파일을 열 수 없음");
    side = read_int(fp);
    vertex_count = read_int(fp);
    edge_count = read_int(fp);
    if (side < 1 || (long long)side * side != vertex_count ||
        edge_count > INT_MAX / 2 - 1)
        die("도시파일 첫 줄 오류");

    ea = xmalloc((size_t)edge_count, sizeof *ea);
    eb = xmalloc((size_t)edge_count, sizeof *eb);
    ew = xmalloc((size_t)edge_count, sizeof *ew);
    start_idx = calloc((size_t)vertex_count + 1, sizeof *start_idx);
    if (start_idx == NULL)
        die("메모리 부족");
    for (i = 0; i < edge_count; i++) {
        ea[i] = read_int(fp);
        eb[i] = read_int(fp);
        ew[i] = read_int(fp);
        if (ea[i] >= vertex_count || eb[i] >= vertex_count)
            die("교차로 번호 오류");
        start_idx[ea[i] + 1]++;
        start_idx[eb[i] + 1]++;
    }
    fclose(fp);

    for (i = 0; i < vertex_count; i++)
        start_idx[i + 1] += start_idx[i];
    to = xmalloc((size_t)edge_count * 2, sizeof *to);
    weight = xmalloc((size_t)edge_count * 2, sizeof *weight);
    fill = xmalloc((size_t)vertex_count, sizeof *fill);
    memcpy(fill, start_idx, (size_t)vertex_count * sizeof *fill);
    for (i = 0; i < edge_count; i++) {
        to[fill[ea[i]]] = eb[i];
        weight[fill[ea[i]]++] = ew[i];
        to[fill[eb[i]]] = ea[i];
        weight[fill[eb[i]]++] = ew[i];
    }
    free(ea);
    free(eb);
    free(ew);
    free(fill);
}

/* ---- 최소 힙 ---- */
static void heap_push(Heap *h, int d, int v)
{
    size_t i = h->size++;

    while (i > 0) {
        size_t p = (i - 1) / 2;

        if (h->a[p].d <= d)
            break;
        h->a[i] = h->a[p];
        i = p;
    }
    h->a[i].d = d;
    h->a[i].v = v;
}

static Item heap_pop(Heap *h)
{
    Item top = h->a[0];
    Item last = h->a[--h->size];
    size_t i = 0, c;

    while ((c = 2 * i + 1) < h->size) {
        if (c + 1 < h->size && h->a[c + 1].d < h->a[c].d)
            c++;
        if (last.d <= h->a[c].d)
            break;
        h->a[i] = h->a[c];
        i = c;
    }
    h->a[i] = last;
    return top;
}

/* ---- 다익스트라: 도착점을 확정하는 순간 멈춘다 ---- */
static void init_search(int s)
{
    int i;

    for (i = 0; i < vertex_count; i++) {
        dist[i] = INT_MAX;
        prev_v[i] = -1;
        done[i] = 0;
    }
    dist[s] = 0;
}

static void dijkstra_heap(int s, int t)
{
    Heap h;

    /* 정점마다 이웃을 한 번만 살피므로 삽입은 많아야 2E + 1번이다. */
    h.a = xmalloc((size_t)edge_count * 2 + 1, sizeof *h.a);
    h.size = 0;
    init_search(s);
    heap_push(&h, 0, s);
    while (h.size > 0) {
        Item it = heap_pop(&h);
        int u = it.v, e;

        popped++;
        if (done[u]) { /* 낡은 항목은 건너뛴다. */
            stale++;
            continue;
        }
        done[u] = 1;
        settled++;
        if (u == t)
            break;
        for (e = start_idx[u]; e < start_idx[u + 1]; e++) {
            int v = to[e], nd = it.d + weight[e];

            scanned++;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev_v[v] = u;
                heap_push(&h, nd, v);
            }
        }
    }
    free(h.a);
}

static void dijkstra_array(int s, int t)
{
    init_search(s);
    for (;;) {
        int u = -1, best = INT_MAX, i, e;

        for (i = 0; i < vertex_count; i++)
            if (!done[i] && dist[i] < best) {
                best = dist[i];
                u = i;
            }
        if (u < 0)
            break;
        done[u] = 1;
        settled++;
        if (u == t)
            break;
        for (e = start_idx[u]; e < start_idx[u + 1]; e++) {
            int v = to[e], nd = best + weight[e];

            scanned++;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev_v[v] = u;
            }
        }
    }
}

/* 미확정 정점의 거리를 도착점 거리로 두고 모든 도로를 양방향으로 검사한다. */
static void verify(int s, int t)
{
    int u, e;

    if (dist[s] != 0)
        die("검사 실패: 출발점의 거리가 0이 아님");
    for (u = 0; u < vertex_count; u++) {
        int du = done[u] ? dist[u] : dist[t];

        for (e = start_idx[u]; e < start_idx[u + 1]; e++) {
            int v = to[e];
            int dv = done[v] ? dist[v] : dist[t];

            if (dv > du + weight[e])
                die("검사 실패: 더 짧은 길이 있음");
        }
    }
}

static void write_path(const char *name, int s, int t)
{
    int *path = xmalloc((size_t)vertex_count, sizeof *path);
    int len = 0, v, i;
    long long sum = 0;
    FILE *fp;

    for (v = t; v != -1; v = prev_v[v]) {
        if (len == vertex_count)
            die("검사 실패: 경로가 순환함");
        path[len++] = v;
    }
    if (path[len - 1] != s)
        die("검사 실패: 경로가 출발점에서 시작하지 않음");
    for (i = len - 1; i > 0; i--) {
        int a = path[i], b = path[i - 1], best = INT_MAX, e;

        for (e = start_idx[a]; e < start_idx[a + 1]; e++)
            if (to[e] == b && weight[e] < best)
                best = weight[e];
        sum += best;
    }
    if (sum != dist[t])
        die("검사 실패: 경로의 시간 합이 거리와 다름");

    fp = fopen(name, "w");
    if (fp == NULL)
        die("경로파일을 만들 수 없음");
    for (i = len - 1; i >= 0; i--)
        fprintf(fp, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(fp) != 0)
        die("경로파일 쓰기 실패");
    free(path);
}

int main(int argc, char **argv)
{
    int r[4], i, s, t, use_array;

    if (argc != 7 && argc != 8) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 "
                        "경로파일 [heap|array]\n", argv[0]);
        return 1;
    }
    use_array = argc == 8 && strcmp(argv[7], "array") == 0;
    load_city(argv[1]);
    for (i = 0; i < 4; i++) {
        char *end;
        long x = strtol(argv[2 + i], &end, 10);

        if (end == argv[2 + i] || *end != '\0' || x < 0 || x >= side)
            die("행이나 열이 도시 범위를 벗어남");
        r[i] = (int)x;
    }
    s = r[0] * side + r[1];
    t = r[2] * side + r[3];

    dist = xmalloc((size_t)vertex_count, sizeof *dist);
    prev_v = xmalloc((size_t)vertex_count, sizeof *prev_v);
    done = xmalloc((size_t)vertex_count, sizeof *done);
    if (use_array)
        dijkstra_array(s, t);
    else
        dijkstra_heap(s, t);
    if (!done[t])
        die("도착점에 갈 수 없음");
    verify(s, t);
    write_path(argv[6], s, t);
    printf("%d\n", dist[t]);

    if (argc == 8)
        fprintf(stderr, "확정 %lld, 꺼냄 %lld, 낡음 %lld (%.2f%%), 이웃 %lld\n",
                settled, popped, stale,
                popped ? 100.0 * (double)stale / (double)popped : 0.0, scanned);

    free(dist);
    free(prev_v);
    free(done);
    free(start_idx);
    free(to);
    free(weight);
    return 0;
}
