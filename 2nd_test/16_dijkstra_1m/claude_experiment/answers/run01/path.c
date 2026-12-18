#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* ---------- 빠른 정수 입력 ---------- */
static FILE *in;
static unsigned char buf[1 << 16];
static size_t buf_len, buf_pos;

static int next_char(void)
{
    if (buf_pos == buf_len) {
        buf_len = fread(buf, 1, sizeof(buf), in);
        buf_pos = 0;
        if (buf_len == 0)
            return EOF;
    }
    return buf[buf_pos++];
}

/* 음이 아닌 정수 하나를 읽는다. 실패하면 0을 돌려준다. */
static int read_int(int *out)
{
    int c = next_char();
    int v = 0;
    while (c != EOF && (c < '0' || c > '9'))
        c = next_char();
    if (c == EOF)
        return 0;
    while (c >= '0' && c <= '9') {
        v = v * 10 + (c - '0');
        c = next_char();
    }
    *out = v;
    return 1;
}

static void *must_alloc(size_t count, size_t size)
{
    void *p = malloc((count ? count : 1) * size);
    if (p == NULL) {
        fprintf(stderr, "메모리가 부족합니다\n");
        exit(1);
    }
    return p;
}

/* ---------- 최소 힙 ---------- */
typedef struct {
    int d; /* 거리 */
    int v; /* 정점 */
} Item;

static Item *heap;
static size_t heap_size, heap_cap;

static void heap_push(int d, int v)
{
    size_t i;
    if (heap_size == heap_cap) {
        size_t cap = heap_cap ? heap_cap * 2 : 1024;
        Item *h = realloc(heap, cap * sizeof(Item));
        if (h == NULL) {
            fprintf(stderr, "메모리가 부족합니다\n");
            exit(1);
        }
        heap = h;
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
    Item top = heap[0];
    Item last = heap[--heap_size];
    size_t i = 0;
    while (2 * i + 1 < heap_size) {
        size_t child = 2 * i + 1;
        if (child + 1 < heap_size && heap[child + 1].d < heap[child].d)
            child++;
        if (last.d <= heap[child].d)
            break;
        heap[i] = heap[child];
        i = child;
    }
    if (heap_size > 0)
        heap[i] = last;
    return top;
}

int main(int argc, char **argv)
{
    int side, n, m;
    int sr, sc, tr, tc, s, t;
    int *ea, *eb, *ew;        /* 입력 도로 */
    int *start, *to, *weight; /* 인접 리스트(연속 배열) */
    int *dist, *prev, *path;
    unsigned char *done;
    long long popped = 0, stale = 0, settled = 0, sum = 0;
    int len = 0, bad = 0;
    FILE *out;

    if (argc != 7) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 경로파일\n", argv[0]);
        return 1;
    }
    in = fopen(argv[1], "rb");
    if (in == NULL) {
        perror(argv[1]);
        return 1;
    }
    if (!read_int(&side) || !read_int(&n) || !read_int(&m) || side <= 0 || n <= 0) {
        fprintf(stderr, "도시 파일의 첫 줄이 잘못되었습니다\n");
        return 1;
    }
    sr = atoi(argv[2]);
    sc = atoi(argv[3]);
    tr = atoi(argv[4]);
    tc = atoi(argv[5]);
    if (sr < 0 || sc < 0 || tr < 0 || tc < 0 ||
        sr >= side || sc >= side || tr >= side || tc >= side) {
        fprintf(stderr, "교차로가 도시 밖에 있습니다\n");
        return 1;
    }
    s = sr * side + sc;
    t = tr * side + tc;
    if (s >= n || t >= n) {
        fprintf(stderr, "교차로 번호가 교차로 수를 넘습니다\n");
        return 1;
    }

    /* 도로를 읽어 정점별로 이어 붙인 인접 리스트를 만든다 */
    ea = must_alloc((size_t)m, sizeof(int));
    eb = must_alloc((size_t)m, sizeof(int));
    ew = must_alloc((size_t)m, sizeof(int));
    start = must_alloc((size_t)n + 2, sizeof(int));
    for (int i = 0; i < n + 2; i++)
        start[i] = 0;
    for (int i = 0; i < m; i++) {
        if (!read_int(&ea[i]) || !read_int(&eb[i]) || !read_int(&ew[i]) ||
            ea[i] >= n || eb[i] >= n) {
            fprintf(stderr, "%d번째 도로가 잘못되었습니다\n", i + 1);
            return 1;
        }
        start[ea[i] + 2]++;
        start[eb[i] + 2]++;
    }
    fclose(in);
    for (int i = 2; i < n + 2; i++)
        start[i] += start[i - 1];
    to = must_alloc(2 * (size_t)m, sizeof(int));
    weight = must_alloc(2 * (size_t)m, sizeof(int));
    for (int i = 0; i < m; i++) {
        int k = start[ea[i] + 1]++;
        to[k] = eb[i];
        weight[k] = ew[i];
        k = start[eb[i] + 1]++;
        to[k] = ea[i];
        weight[k] = ew[i];
    }
    /* 이제 v의 이웃은 start[v] ~ start[v + 1] - 1 에 있다 */
    free(ea);
    free(eb);
    free(ew);

    dist = must_alloc((size_t)n, sizeof(int));
    prev = must_alloc((size_t)n, sizeof(int));
    done = must_alloc((size_t)n, 1);
    for (int i = 0; i < n; i++) {
        dist[i] = INT_MAX;
        prev[i] = -1;
        done[i] = 0;
    }

    dist[s] = 0;
    heap_push(0, s);
    while (heap_size > 0) {
        Item cur = heap_pop();
        int u = cur.v;
        popped++;
        if (done[u]) { /* 낡은 항목은 건너뛴다 */
            stale++;
            continue;
        }
        done[u] = 1;
        settled++;
        if (u == t)
            break;
        for (int k = start[u]; k < start[u + 1]; k++) {
            int v = to[k];
            int nd = cur.d + weight[k];
            if (!done[v] && nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                heap_push(nd, v);
            }
        }
    }
    if (!done[t]) {
        fprintf(stderr, "도착점에 갈 수 없습니다\n");
        return 1;
    }

    /* 경로 복원: 도착점에서 거꾸로 따라간 뒤 뒤집어 쓴다 */
    path = must_alloc((size_t)n, sizeof(int));
    for (int v = t; v != -1; v = prev[v])
        path[len++] = v;
    out = fopen(argv[6], "w");
    if (out == NULL) {
        perror(argv[6]);
        return 1;
    }
    for (int i = len - 1; i >= 0; i--)
        fprintf(out, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(out) != 0) {
        perror(argv[6]);
        return 1;
    }

    /* 검사: 미확정 정점의 거리는 도착점의 거리로 둔다 */
    for (int u = 0; u < n; u++) {
        long long du = done[u] ? dist[u] : dist[t];
        for (int k = start[u]; k < start[u + 1]; k++) {
            int v = to[k];
            long long dv = done[v] ? dist[v] : dist[t];
            if (dv > du + weight[k])
                bad++;
        }
    }
    for (int i = len - 1; i > 0; i--) {
        int best = INT_MAX;
        for (int k = start[path[i]]; k < start[path[i] + 1]; k++)
            if (to[k] == path[i - 1] && weight[k] < best)
                best = weight[k];
        sum += best;
    }
    if (dist[s] != 0 || path[len - 1] != s || sum != dist[t])
        bad++;

    printf("%d\n", dist[t]);
    fprintf(stderr, "교차로 %d개 경로, 확정 %lld, 꺼냄 %lld, 낡은 항목 %lld (%.2f%%), 검사 오류 %d\n",
            len, settled, popped, stale, 100.0 * (double)stale / (double)popped, bad);

    free(path);
    free(done);
    free(prev);
    free(dist);
    free(weight);
    free(to);
    free(start);
    free(heap);
    return bad ? 1 : 0;
}
