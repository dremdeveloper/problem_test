/* 바둑판 도시의 최단 경로 (인접 리스트 + 직접 만든 최소 힙)
 * ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [compare]
 * 표준 출력: 최단 시간
 * 표준 오류: 꺼낸 항목과 낡은 항목의 수, 거리 검사 결과
 * compare를 붙이면 배열 방식도 끝까지 돌려 모든 거리를 대조한다(2초 제한). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

typedef long long ll;
#define INF LLONG_MAX

typedef struct { int to, w; } Edge;
typedef struct {
    int side, n;
    ll m;
    int *first; /* 정점 v의 이웃은 adj[first[v]] ~ adj[first[v + 1] - 1] */
    Edge *adj;
} Graph;

typedef struct { ll d; int v; } Item;
typedef struct { Item *a; size_t n, cap; } Heap;

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1);
    if (p == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    return p;
}

/* ---------- 최소 힙 ---------- */
static void heap_push(Heap *h, ll d, int v)
{
    if (h->n == h->cap) {
        size_t cap = h->cap ? h->cap * 2 : 1024;
        Item *p = realloc(h->a, cap * sizeof *p);
        if (p == NULL) {
            fprintf(stderr, "메모리 부족\n");
            exit(1);
        }
        h->a = p;
        h->cap = cap;
    }
    size_t i = h->n++;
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
    Item x = h->a[--h->n];
    size_t i = 0, c;
    while ((c = 2 * i + 1) < h->n) {
        if (c + 1 < h->n && h->a[c + 1].d < h->a[c].d)
            c++;
        if (x.d <= h->a[c].d)
            break;
        h->a[i] = h->a[c];
        i = c;
    }
    h->a[i] = x;
    return top;
}

/* ---------- 도시 읽기 ---------- */
static int read_int(FILE *f, ll *out)
{
    int c = getc(f);
    while (c != EOF && (c < '0' || c > '9') && c != '-')
        c = getc(f);
    if (c == EOF)
        return 0;
    int neg = 0;
    if (c == '-') {
        neg = 1;
        c = getc(f);
    }
    ll x = 0;
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        c = getc(f);
    }
    *out = neg ? -x : x;
    return 1;
}

static void read_city(const char *name, Graph *g)
{
    FILE *f = fopen(name, "r");
    ll side, n, m;
    if (f == NULL) {
        fprintf(stderr, "도시 파일을 열 수 없습니다: %s\n", name);
        exit(1);
    }
    if (!read_int(f, &side) || !read_int(f, &n) || !read_int(f, &m) || side <= 0 ||
        n != side * side || n > INT_MAX - 2 || m < 0 || m > INT_MAX / 2) {
        fprintf(stderr, "도시 파일의 첫 줄이 잘못됐습니다\n");
        exit(1);
    }
    g->side = (int)side;
    g->n = (int)n;
    g->m = m;

    int *ea = xmalloc((size_t)m * sizeof *ea);
    int *eb = xmalloc((size_t)m * sizeof *eb);
    int *ew = xmalloc((size_t)m * sizeof *ew);
    g->first = calloc((size_t)n + 2, sizeof *g->first);
    g->adj = xmalloc((size_t)m * 2 * sizeof *g->adj);
    if (g->first == NULL) {
        fprintf(stderr, "메모리 부족\n");
        exit(1);
    }
    for (ll i = 0; i < m; i++) {
        ll a, b, w;
        if (!read_int(f, &a) || !read_int(f, &b) || !read_int(f, &w) || a < 0 || a >= n ||
            b < 0 || b >= n || w < 0 || w > INT_MAX) {
            fprintf(stderr, "%lld번째 도로가 잘못됐습니다\n", i + 1);
            exit(1);
        }
        ea[i] = (int)a;
        eb[i] = (int)b;
        ew[i] = (int)w;
        g->first[a + 2]++;
        g->first[b + 2]++;
    }
    fclose(f);

    /* first[v + 1]을 채우는 위치로 쓰면, 다 채운 뒤 first[v]가 시작 위치가 된다 */
    for (int v = 2; v <= g->n + 1; v++)
        g->first[v] += g->first[v - 1];
    for (ll i = 0; i < m; i++) {
        Edge *e = &g->adj[g->first[ea[i] + 1]++];
        e->to = eb[i];
        e->w = ew[i];
        e = &g->adj[g->first[eb[i] + 1]++];
        e->to = ea[i];
        e->w = ew[i];
    }
    free(ea);
    free(eb);
    free(ew);
}

static void init(const Graph *g, int s, ll *d, int *prev, char *done)
{
    for (int v = 0; v < g->n; v++) {
        d[v] = INF;
        prev[v] = -1;
        done[v] = 0;
    }
    d[s] = 0;
}

/* ---------- 최소 힙 다익스트라. t < 0이면 끝까지 돈다 ---------- */
static void dijkstra_heap(const Graph *g, int s, int t, ll *d, int *prev, char *done,
                          ll *popped, ll *stale)
{
    Heap h = {NULL, 0, 0};
    *popped = *stale = 0;
    init(g, s, d, prev, done);
    heap_push(&h, 0, s);
    while (h.n > 0) {
        Item x = heap_pop(&h);
        int u = x.v;
        (*popped)++;
        if (done[u]) { /* 이미 확정된 정점의 낡은 항목은 건너뛴다 */
            (*stale)++;
            continue;
        }
        done[u] = 1;
        if (u == t)
            break;
        for (int i = g->first[u]; i < g->first[u + 1]; i++) {
            int v = g->adj[i].to;
            ll nd = x.d + g->adj[i].w;
            if (!done[v] && nd < d[v]) {
                d[v] = nd;
                prev[v] = u;
                heap_push(&h, nd, v);
            }
        }
    }
    free(h.a);
}

/* ---------- 배열을 훑는 다익스트라. 제한 시간을 넘기면 0을 돌려준다 ---------- */
static int dijkstra_array(const Graph *g, int s, ll *d, int *prev, char *done, double limit)
{
    clock_t t0 = clock();
    init(g, s, d, prev, done);
    for (int k = 0; k < g->n; k++) {
        int u = -1;
        for (int v = 0; v < g->n; v++)
            if (!done[v] && d[v] != INF && (u < 0 || d[v] < d[u]))
                u = v;
        if (u < 0)
            break;
        done[u] = 1;
        for (int i = g->first[u]; i < g->first[u + 1]; i++) {
            int v = g->adj[i].to;
            ll nd = d[u] + g->adj[i].w;
            if (!done[v] && nd < d[v]) {
                d[v] = nd;
                prev[v] = u;
            }
        }
        if (k % 64 == 0 && (double)(clock() - t0) / CLOCKS_PER_SEC > limit)
            return 0;
    }
    return 1;
}

static void compare(const Graph *g, int s)
{
    size_t n = (size_t)g->n;
    ll *d1 = xmalloc(n * sizeof *d1), *d2 = xmalloc(n * sizeof *d2);
    int *prev = xmalloc(n * sizeof *prev);
    char *done = xmalloc(n);
    ll popped, stale;

    clock_t t0 = clock();
    dijkstra_heap(g, s, -1, d1, prev, done, &popped, &stale);
    fprintf(stderr, "힙 방식(전체) %.3f초, 꺼낸 항목 %lld, 낡은 항목 %lld (%.2f%%)\n",
            (double)(clock() - t0) / CLOCKS_PER_SEC, popped, stale,
            100.0 * (double)stale / (double)popped);
    t0 = clock();
    if (dijkstra_array(g, s, d2, prev, done, 2.0)) {
        double sec = (double)(clock() - t0) / CLOCKS_PER_SEC;
        ll diff = 0;
        for (size_t v = 0; v < n; v++)
            diff += d1[v] != d2[v];
        fprintf(stderr, "배열 방식(전체) %.3f초, 거리가 다른 정점 %lld\n", sec, diff);
    } else {
        fprintf(stderr, "배열 방식(전체) 시간 초과(2초에서 중단)\n");
    }
    free(d1);
    free(d2);
    free(prev);
    free(done);
}

int main(int argc, char **argv)
{
    if (argc < 7) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 경로파일 [compare]\n",
                argv[0]);
        return 1;
    }
    Graph g;
    read_city(argv[1], &g);
    int sr = atoi(argv[2]), sc = atoi(argv[3]), tr = atoi(argv[4]), tc = atoi(argv[5]);
    if (sr < 0 || sc < 0 || tr < 0 || tc < 0 || sr >= g.side || sc >= g.side ||
        tr >= g.side || tc >= g.side) {
        fprintf(stderr, "행과 열은 0부터 %d까지입니다\n", g.side - 1);
        return 1;
    }
    int s = sr * g.side + sc, t = tr * g.side + tc;

    size_t n = (size_t)g.n;
    ll *d = xmalloc(n * sizeof *d);
    int *prev = xmalloc(n * sizeof *prev);
    int *road = xmalloc(n * sizeof *road);
    char *done = xmalloc(n);
    ll popped, stale;

    clock_t t0 = clock();
    dijkstra_heap(&g, s, t, d, prev, done, &popped, &stale);
    double sec = (double)(clock() - t0) / CLOCKS_PER_SEC;
    if (!done[t]) {
        fprintf(stderr, "도착점에 갈 수 없습니다\n");
        printf("-1\n");
        return 1;
    }

    /* 경로 복원: 도착점에서 거꾸로 모은 뒤 뒤집어 쓴다 */
    size_t len = 0;
    for (int v = t; v != -1; v = prev[v])
        road[len++] = v;
    FILE *out = fopen(argv[6], "w");
    if (out == NULL) {
        fprintf(stderr, "경로 파일을 쓸 수 없습니다: %s\n", argv[6]);
        return 1;
    }
    for (size_t i = len; i-- > 0;)
        fprintf(out, "%d %d\n", road[i] / g.side, road[i] % g.side);
    fclose(out);
    printf("%lld\n", d[t]);

    /* 검사: 미확정 정점의 거리는 도착점의 확정 거리로 둔다 */
    ll bad = 0, sum = 0;
    for (int u = 0; u < g.n; u++) {
        ll du = done[u] ? d[u] : d[t];
        for (int i = g.first[u]; i < g.first[u + 1]; i++) {
            int v = g.adj[i].to;
            ll dv = done[v] ? d[v] : d[t];
            if (dv > du + g.adj[i].w)
                bad++;
        }
    }
    for (size_t i = len - 1; i > 0; i--) {
        int u = road[i], v = road[i - 1];
        ll best = INF;
        for (int j = g.first[u]; j < g.first[u + 1]; j++)
            if (g.adj[j].to == v && g.adj[j].w < best)
                best = g.adj[j].w;
        sum += best;
    }
    fprintf(stderr, "탐색 %.3f초, 확정 %lld, 꺼낸 항목 %lld, 낡은 항목 %lld (%.2f%%)\n", sec,
            popped - stale, popped, stale, 100.0 * (double)stale / (double)popped);
    fprintf(stderr, "검사: d(출발)=%lld, 조건을 어긴 도로 %lld, 경로 합 %lld (%s)\n", d[s], bad,
            sum, d[s] == 0 && bad == 0 && sum == d[t] ? "통과" : "실패");

    if (argc > 7 && strcmp(argv[7], "compare") == 0)
        compare(&g, s);

    free(d);
    free(prev);
    free(road);
    free(done);
    free(g.first);
    free(g.adj);
    return 0;
}
