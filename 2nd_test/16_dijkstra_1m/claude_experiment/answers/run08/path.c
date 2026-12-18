#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

/* 사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [array|noskip]
 * 표준 출력에는 최단 시간만 낸다. 검사와 측정값은 표준 오류로 낸다.
 *   array : 배열을 훑어 최솟값을 찾는 방식(2초를 넘으면 중단)
 *   noskip: 낡은 항목을 건너뛰지 않는 최소 힙(비교 실험용) */

#define INF LLONG_MAX

static void die(const char *msg)
{
    fprintf(stderr, "오류: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1);
    if (!p)
        die("메모리 부족");
    return p;
}

/* ---------- 빠른 정수 입력 ---------- */
static char iobuf[1 << 16];
static size_t iolen, iopos;

static int next_char(FILE *f)
{
    if (iopos == iolen) {
        iolen = fread(iobuf, 1, sizeof iobuf, f);
        iopos = 0;
        if (iolen == 0)
            return EOF;
    }
    return (unsigned char)iobuf[iopos++];
}

static int read_int(FILE *f)
{
    long long x = 0;
    int c = next_char(f);
    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = next_char(f);
    if (c < '0' || c > '9')
        die("도시 파일의 형식이 잘못되었습니다");
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        if (x > INT_MAX)
            die("도시 파일의 숫자가 너무 큽니다");
        c = next_char(f);
    }
    return (int)x;
}

/* ---------- 인접 리스트: u의 이웃은 to[start[u]] ~ to[start[u+1]-1] ---------- */
static int side, n, m;
static int *start, *to, *wt;

static void load_city(const char *name)
{
    FILE *f = fopen(name, "rb");
    int *ea, *eb, *ew, *fill;

    if (!f)
        die("도시 파일을 열 수 없습니다");
    side = read_int(f);
    n = read_int(f);
    m = read_int(f);
    if (side < 1 || (long long)side * side != n)
        die("교차로 수가 한 변의 제곱이 아닙니다");
    if (m > INT_MAX / 2)
        die("도로가 너무 많습니다");

    ea = xmalloc((size_t)m * sizeof *ea);
    eb = xmalloc((size_t)m * sizeof *eb);
    ew = xmalloc((size_t)m * sizeof *ew);
    start = calloc((size_t)n + 1, sizeof *start);
    if (!start)
        die("메모리 부족");
    for (int i = 0; i < m; i++) {
        ea[i] = read_int(f);
        eb[i] = read_int(f);
        ew[i] = read_int(f);
        if (ea[i] >= n || eb[i] >= n)
            die("교차로 번호가 범위를 벗어났습니다");
        start[ea[i] + 1]++;
        start[eb[i] + 1]++;
    }
    fclose(f);
    for (int v = 0; v < n; v++)
        start[v + 1] += start[v];

    to = xmalloc(2 * (size_t)m * sizeof *to);
    wt = xmalloc(2 * (size_t)m * sizeof *wt);
    fill = xmalloc((size_t)n * sizeof *fill);
    memcpy(fill, start, (size_t)n * sizeof *fill);
    for (int i = 0; i < m; i++) {
        int a = ea[i], b = eb[i];
        to[fill[a]] = b;
        wt[fill[a]++] = ew[i];
        to[fill[b]] = a;
        wt[fill[b]++] = ew[i];
    }
    free(fill);
    free(ea);
    free(eb);
    free(ew);
}

/* ---------- 최소 힙 ---------- */
typedef struct {
    long long d;
    int v;
} Item;

static Item *heap;
static int heap_size, heap_cap;

static void heap_push(long long d, int v)
{
    int i;
    if (heap_size == heap_cap) {
        heap_cap = heap_cap ? heap_cap * 2 : 1024;
        heap = realloc(heap, (size_t)heap_cap * sizeof *heap);
        if (!heap)
            die("메모리 부족");
    }
    i = heap_size++;
    while (i > 0 && heap[(i - 1) / 2].d > d) {
        heap[i] = heap[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap[i].d = d;
    heap[i].v = v;
}

static Item heap_pop(void)
{
    Item top = heap[0], last = heap[--heap_size];
    int i = 0;
    for (;;) {
        int c = 2 * i + 1;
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
static long long *dist;
static int *prev_v;
static char *done;
static long long pops, stale, scans, settled;

static void init_dist(int s)
{
    for (int v = 0; v < n; v++) {
        dist[v] = INF;
        prev_v[v] = -1;
        done[v] = 0;
    }
    dist[s] = 0;
}

static void dijkstra_heap(int s, int t, int skip)
{
    init_dist(s);
    heap_push(0, s);
    while (heap_size > 0) {
        Item it = heap_pop();
        int u = it.v;
        pops++;
        if (done[u]) {              /* 이미 확정된 정점의 낡은 항목 */
            stale++;
            if (skip)
                continue;
        } else {
            done[u] = 1;
            settled++;
        }
        if (u == t)
            return;
        for (int e = start[u]; e < start[u + 1]; e++) {
            long long nd = dist[u] + wt[e];
            scans++;
            if (nd < dist[to[e]]) {
                dist[to[e]] = nd;
                prev_v[to[e]] = u;
                heap_push(nd, to[e]);
            }
        }
    }
}

/* 2초를 넘으면 0을 돌려준다 */
static int dijkstra_array(int s, int t)
{
    clock_t begin = clock();
    init_dist(s);
    for (int round = 0; round < n; round++) {
        int u = -1;
        if ((double)(clock() - begin) / CLOCKS_PER_SEC > 2.0)
            return 0;
        for (int v = 0; v < n; v++)
            if (!done[v] && dist[v] != INF && (u < 0 || dist[v] < dist[u]))
                u = v;
        if (u < 0)
            return 1;
        done[u] = 1;
        settled++;
        if (u == t)
            return 1;
        for (int e = start[u]; e < start[u + 1]; e++) {
            long long nd = dist[u] + wt[e];
            scans++;
            if (nd < dist[to[e]]) {
                dist[to[e]] = nd;
                prev_v[to[e]] = u;
            }
        }
    }
    return 1;
}

/* ---------- 검사 ---------- */
static int check_result(int s, int t, const int *path, int len)
{
    long long limit = dist[t], sum = 0;

    if (dist[s] != 0)
        return 0;
    /* 미확정 정점의 거리는 도착점의 확정 거리로 본다 */
    for (int u = 0; u < n; u++) {
        long long du = done[u] ? dist[u] : limit;
        for (int e = start[u]; e < start[u + 1]; e++) {
            long long dv = done[to[e]] ? dist[to[e]] : limit;
            if (dv > du + wt[e])
                return 0;
        }
    }
    if (path[0] != s || path[len - 1] != t)
        return 0;
    for (int i = 0; i + 1 < len; i++) {
        int best = -1;
        for (int e = start[path[i]]; e < start[path[i] + 1]; e++)
            if (to[e] == path[i + 1] && (best < 0 || wt[e] < best))
                best = wt[e];
        if (best < 0)
            return 0;
        sum += best;
    }
    return sum == limit;
}

static int parse_coord(const char *s)
{
    char *end;
    long x = strtol(s, &end, 10);
    if (end == s || *end != '\0' || x < 0 || x >= side)
        die("행과 열은 0부터 한 변 - 1까지입니다");
    return (int)x;
}

int main(int argc, char **argv)
{
    int s, t, len = 0, use_array = 0, skip = 1, r, c;
    int *path;
    clock_t begin;
    FILE *out;

    if (argc != 7 && argc != 8) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 경로파일 [array|noskip]\n",
                argv[0]);
        return 1;
    }
    if (argc == 8) {
        if (strcmp(argv[7], "array") == 0)
            use_array = 1;
        else if (strcmp(argv[7], "noskip") == 0)
            skip = 0;
        else
            die("마지막 인자는 array나 noskip이어야 합니다");
    }

    load_city(argv[1]);
    r = parse_coord(argv[2]);
    c = parse_coord(argv[3]);
    s = r * side + c;
    r = parse_coord(argv[4]);
    c = parse_coord(argv[5]);
    t = r * side + c;

    dist = xmalloc((size_t)n * sizeof *dist);
    prev_v = xmalloc((size_t)n * sizeof *prev_v);
    done = xmalloc((size_t)n);

    begin = clock();
    if (use_array) {
        if (!dijkstra_array(s, t)) {
            fprintf(stderr, "시간 초과: 2초 안에 정점 %lld개까지 확정하고 중단\n", settled);
            return 2;
        }
    } else {
        dijkstra_heap(s, t, skip);
    }
    fprintf(stderr, "탐색 %.3f초, 확정 %lld개, 이웃을 살핀 횟수 %lld\n",
            (double)(clock() - begin) / CLOCKS_PER_SEC, settled, scans);
    if (!use_array)
        fprintf(stderr, "꺼낸 항목 %lld개 중 낡은 항목 %lld개(%.1f%%)\n",
                pops, stale, 100.0 * (double)stale / (double)pops);

    if (!done[t])
        die("도착점에 갈 수 없습니다");

    /* 이전 정점을 거꾸로 따라간 뒤 뒤집는다 */
    for (int v = t; v != -1; v = prev_v[v])
        len++;
    path = xmalloc((size_t)len * sizeof *path);
    for (int v = t, i = len - 1; v != -1; v = prev_v[v])
        path[i--] = v;

    if (!check_result(s, t, path, len))
        die("결과 검사에 실패했습니다");

    out = fopen(argv[6], "w");
    if (!out)
        die("경로 파일을 만들 수 없습니다");
    for (int i = 0; i < len; i++)
        fprintf(out, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(out) != 0)
        die("경로 파일을 쓰지 못했습니다");

    printf("%lld\n", dist[t]);
    return 0;
}
