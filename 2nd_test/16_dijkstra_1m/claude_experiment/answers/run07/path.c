/* 바둑판 도시의 최단 경로 (다익스트라 + 직접 만든 최소 힙)
 * 사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [array]
 *   마지막에 array를 붙이면 힙 대신 배열을 훑어 최솟값을 찾는다(작은 도시 대조용).
 * 표준 출력: 최단 시간.  표준 오류: 통계와 검사 결과. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define INF UINT32_MAX

typedef struct { uint32_t to, w; } Arc;

static void die(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void *xmalloc(size_t size)
{
    void *p = malloc(size ? size : 1);
    if (p == NULL)
        die("메모리 부족");
    return p;
}

/* ---------- 빠른 정수 입력 ---------- */
static FILE *in;
static unsigned char buf[1 << 16];
static size_t buf_len, buf_pos;

static int next_byte(void)
{
    if (buf_pos == buf_len) {
        buf_len = fread(buf, 1, sizeof buf, in);
        buf_pos = 0;
        if (buf_len == 0)
            return EOF;
    }
    return buf[buf_pos++];
}

static uint32_t read_uint(void)
{
    uint64_t x = 0;
    int c = next_byte();

    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = next_byte();
    if (c < '0' || c > '9')
        die("도시 파일 형식이 잘못되었습니다");
    while (c >= '0' && c <= '9') {
        x = x * 10 + (uint64_t)(c - '0');
        if (x >= INF)
            die("도시 파일의 수가 너무 큽니다");
        c = next_byte();
    }
    return (uint32_t)x;
}

/* ---------- 최소 힙: 위쪽 32비트는 거리, 아래쪽 32비트는 정점 ---------- */
static uint64_t *heap;
static size_t heap_size, heap_cap;

static void heap_push(uint32_t d, uint32_t v)
{
    uint64_t x = (uint64_t)d << 32 | v;
    size_t i;

    if (heap_size == heap_cap) {
        size_t cap = heap_cap ? heap_cap * 2 : 1024;
        uint64_t *p = realloc(heap, cap * sizeof *p);
        if (p == NULL)
            die("메모리 부족");
        heap = p;
        heap_cap = cap;
    }
    i = heap_size++;
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (heap[parent] <= x)
            break;
        heap[i] = heap[parent];
        i = parent;
    }
    heap[i] = x;
}

static uint64_t heap_pop(void)      /* heap_size > 0 일 때만 부른다 */
{
    uint64_t top = heap[0];
    uint64_t x = heap[--heap_size];
    size_t i = 0;

    for (;;) {
        size_t child = 2 * i + 1;
        if (child >= heap_size)
            break;
        if (child + 1 < heap_size && heap[child + 1] < heap[child])
            child++;
        if (x <= heap[child])
            break;
        heap[i] = heap[child];
        i = child;
    }
    heap[i] = x;
    return top;
}

int main(int argc, char **argv)
{
    uint32_t side, V, E, i, s, t, v;
    uint32_t *ea, *eb, *ew, *off, *pos, *dist, *prev, *path;
    unsigned char *done;
    Arc *adj;
    unsigned long long pops = 0, stale = 0, scanned = 0, settled = 0, sum = 0;
    size_t len = 0, k, bad = 0;
    int use_array, a;
    long q[4];
    clock_t begin;
    double seconds;
    FILE *out;

    if (argc != 7 && !(argc == 8 && strcmp(argv[7], "array") == 0))
        die("사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [array]");
    use_array = argc == 8;

    in = fopen(argv[1], "rb");
    if (in == NULL)
        die("도시 파일을 열 수 없습니다");
    side = read_uint();
    V = read_uint();
    E = read_uint();
    if (side == 0 || (uint64_t)side * side != V || E > INF / 2)
        die("도시 파일의 첫 줄이 잘못되었습니다");

    for (a = 0; a < 4; a++) {
        char *end;
        q[a] = strtol(argv[2 + a], &end, 10);
        if (end == argv[2 + a] || *end != '\0' || q[a] < 0 || q[a] >= (long)side)
            die("출발점이나 도착점이 도시를 벗어났습니다");
    }
    s = (uint32_t)q[0] * side + (uint32_t)q[1];
    t = (uint32_t)q[2] * side + (uint32_t)q[3];

    /* 도로를 읽어 인접 리스트(한 배열에 이어 붙인 형태)를 만든다 */
    ea = xmalloc((size_t)E * sizeof *ea);
    eb = xmalloc((size_t)E * sizeof *eb);
    ew = xmalloc((size_t)E * sizeof *ew);
    off = calloc((size_t)V + 1, sizeof *off);
    if (off == NULL)
        die("메모리 부족");
    for (i = 0; i < E; i++) {
        ea[i] = read_uint();
        eb[i] = read_uint();
        ew[i] = read_uint();
        if (ea[i] >= V || eb[i] >= V)
            die("도로의 교차로 번호가 잘못되었습니다");
        off[ea[i] + 1]++;
        off[eb[i] + 1]++;
    }
    fclose(in);
    for (v = 0; v < V; v++)
        off[v + 1] += off[v];
    pos = xmalloc((size_t)V * sizeof *pos);
    memcpy(pos, off, (size_t)V * sizeof *pos);
    adj = xmalloc((size_t)E * 2 * sizeof *adj);
    for (i = 0; i < E; i++) {
        Arc x, y;
        x.to = eb[i]; x.w = ew[i];
        y.to = ea[i]; y.w = ew[i];
        adj[pos[ea[i]]++] = x;
        adj[pos[eb[i]]++] = y;
    }
    free(pos);

    dist = xmalloc((size_t)V * sizeof *dist);
    prev = xmalloc((size_t)V * sizeof *prev);
    done = calloc(V, 1);
    if (done == NULL)
        die("메모리 부족");
    for (v = 0; v < V; v++) {
        dist[v] = INF;
        prev[v] = INF;
    }

    /* ---------- 다익스트라 ---------- */
    begin = clock();
    dist[s] = 0;
    if (!use_array)
        heap_push(0, s);
    for (;;) {
        uint32_t u, j;

        if (use_array) {
            uint32_t best = INF;
            u = INF;
            for (v = 0; v < V; v++)
                if (!done[v] && dist[v] < best) {
                    best = dist[v];
                    u = v;
                }
            if (u == INF)
                break;
        } else {
            if (heap_size == 0)
                break;
            u = (uint32_t)heap_pop();
            pops++;
            if (done[u]) {          /* 이미 확정된 정점의 낡은 항목 */
                stale++;
                continue;
            }
        }
        done[u] = 1;
        settled++;
        if (u == t)
            break;
        for (j = off[u]; j < off[u + 1]; j++) {
            uint32_t to = adj[j].to;
            uint64_t nd = (uint64_t)dist[u] + adj[j].w;
            scanned++;
            if (!done[to] && nd < dist[to]) {
                dist[to] = (uint32_t)nd;
                prev[to] = u;
                if (!use_array)
                    heap_push((uint32_t)nd, to);
            }
        }
    }
    seconds = (double)(clock() - begin) / CLOCKS_PER_SEC;
    if (!done[t])
        die("도착점까지 가는 길이 없습니다");

    /* ---------- 경로 복원 ---------- */
    path = xmalloc((size_t)V * sizeof *path);
    for (v = t; ; v = prev[v]) {
        path[len++] = v;
        if (v == s)
            break;
    }
    out = fopen(argv[6], "w");
    if (out == NULL)
        die("경로 파일을 열 수 없습니다");
    for (k = len; k-- > 0; )
        fprintf(out, "%u %u\n", (unsigned)(path[k] / side), (unsigned)(path[k] % side));
    if (fclose(out) != 0)
        die("경로 파일을 쓰지 못했습니다");

    /* ---------- 검사 ---------- */
    for (k = len - 1; k > 0; k--) {     /* path[k] -> path[k-1] */
        uint32_t u = path[k], j, best = INF;
        for (j = off[u]; j < off[u + 1]; j++)
            if (adj[j].to == path[k - 1] && adj[j].w < best)
                best = adj[j].w;
        sum += best;
    }
    for (i = 0; i < E; i++) {           /* 미확정 정점은 도착점의 거리로 둔다 */
        uint64_t da = done[ea[i]] ? dist[ea[i]] : dist[t];
        uint64_t db = done[eb[i]] ? dist[eb[i]] : dist[t];
        if (da > db + ew[i] || db > da + ew[i])
            bad++;
    }

    printf("%u\n", (unsigned)dist[t]);

    fprintf(stderr, "방식 %s, 탐색 %.3f초, 확정 %llu, 이웃 확인 %llu\n",
            use_array ? "배열" : "최소 힙", seconds, settled, scanned);
    if (pops > 0)
        fprintf(stderr, "꺼낸 항목 %llu, 낡은 항목 %llu (%.1f%%)\n",
                pops, stale, 100.0 * (double)stale / (double)pops);
    fprintf(stderr, "경로 교차로 %lu개, 출발점 거리 %u, 경로 합 %llu (%s), 부등식 위반 %lu건\n",
            (unsigned long)len, (unsigned)dist[s], sum,
            sum == dist[t] ? "일치" : "불일치", (unsigned long)bad);
    if (dist[s] != 0 || sum != dist[t] || bad != 0)
        return 1;

    free(path); free(done); free(prev); free(dist); free(adj);
    free(off); free(ew); free(eb); free(ea); free(heap);
    return 0;
}
