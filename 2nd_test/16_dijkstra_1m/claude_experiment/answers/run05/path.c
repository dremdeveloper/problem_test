/*
 * ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [--array] [--stats]
 *   --array  최소 힙 대신 배열을 훑어 최솟값을 찾는다(작은 도시 대조용).
 *   --stats  낡은 항목 비율과 검사 결과를 표준 오류로 낸다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef long long ll;
#define INF 0x3fffffffffffffffLL

typedef struct { int to, w; } Arc;
typedef struct { ll d; int v; } Item;

/* ---------- 최소 힙 ---------- */
typedef struct { Item *a; size_t n, cap; } Heap;

static void die(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1);
    if (p == NULL)
        die("메모리가 부족합니다.");
    return p;
}

static void heap_push(Heap *h, ll d, int v)
{
    size_t i;

    if (h->n == h->cap) {
        size_t cap = h->cap ? h->cap * 2 : 1024;
        Item *p = realloc(h->a, cap * sizeof *p);
        if (p == NULL)
            die("메모리가 부족합니다.");
        h->a = p;
        h->cap = cap;
    }
    i = h->n++;
    while (i > 0) {
        size_t up = (i - 1) / 2;
        if (h->a[up].d <= d)
            break;
        h->a[i] = h->a[up];
        i = up;
    }
    h->a[i].d = d;
    h->a[i].v = v;
}

static Item heap_pop(Heap *h)
{
    Item top = h->a[0], last = h->a[--h->n];
    size_t i = 0;

    for (;;) {
        size_t c = 2 * i + 1;
        if (c >= h->n)
            break;
        if (c + 1 < h->n && h->a[c + 1].d < h->a[c].d)
            c++;
        if (last.d <= h->a[c].d)
            break;
        h->a[i] = h->a[c];
        i = c;
    }
    h->a[i] = last;
    return top;
}

/* ---------- 그래프 ---------- */
static int side, V;
static ll E;
static ll *first;               /* 정점 v의 이웃은 arc[first[v]] .. arc[first[v+1]-1] */
static Arc *arc;

static void load_city(const char *name)
{
    FILE *f = fopen(name, "r");
    int *a, *b, *w;
    ll i, *pos;
    int v;

    if (f == NULL)
        die("도시 파일을 열 수 없습니다.");
    if (fscanf(f, "%d %d %lld", &side, &V, &E) != 3 || side <= 0 || V <= 0 || E < 0
        || (ll)side * side != V)
        die("도시 파일의 첫 줄이 잘못되었습니다.");
    a = xmalloc((size_t)E * sizeof *a);
    b = xmalloc((size_t)E * sizeof *b);
    w = xmalloc((size_t)E * sizeof *w);
    first = calloc((size_t)V + 1, sizeof *first);
    if (first == NULL)
        die("메모리가 부족합니다.");
    for (i = 0; i < E; i++) {
        if (fscanf(f, "%d %d %d", &a[i], &b[i], &w[i]) != 3)
            die("도로 줄을 읽지 못했습니다.");
        if (a[i] < 0 || a[i] >= V || b[i] < 0 || b[i] >= V || w[i] < 0)
            die("도로의 값이 범위를 벗어났습니다.");
        first[a[i] + 1]++;
        first[b[i] + 1]++;
    }
    fclose(f);
    for (v = 0; v < V; v++)
        first[v + 1] += first[v];
    arc = xmalloc((size_t)(2 * E) * sizeof *arc);
    pos = xmalloc((size_t)V * sizeof *pos);
    memcpy(pos, first, (size_t)V * sizeof *pos);
    for (i = 0; i < E; i++) {
        Arc x;
        x.w = w[i];
        x.to = b[i];
        arc[pos[a[i]]++] = x;
        x.to = a[i];
        arc[pos[b[i]]++] = x;
    }
    free(pos);
    free(a);
    free(b);
    free(w);
}

/* ---------- 다익스트라 ---------- */
static ll *dist;
static int *prev_v;
static char *done;
static ll popped, stale, settled;

static void relax(int u, Heap *h)
{
    ll i;

    for (i = first[u]; i < first[u + 1]; i++) {
        int v = arc[i].to;
        ll nd = dist[u] + arc[i].w;
        if (nd < dist[v]) {
            dist[v] = nd;
            prev_v[v] = u;
            if (h != NULL)
                heap_push(h, nd, v);
        }
    }
}

static void run_heap(int s, int t)
{
    Heap h = {NULL, 0, 0};

    heap_push(&h, 0, s);
    while (h.n > 0) {
        Item x = heap_pop(&h);
        popped++;
        if (done[x.v]) {        /* 이미 확정된 정점의 낡은 항목 */
            stale++;
            continue;
        }
        done[x.v] = 1;
        settled++;
        if (x.v == t)
            break;
        relax(x.v, &h);
    }
    free(h.a);
}

static void run_array(int s, int t)
{
    (void)s;
    for (;;) {
        int v, u = -1;
        ll best = INF;
        for (v = 0; v < V; v++)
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
        relax(u, NULL);
    }
}

/* 일찍 끝냈으므로 미확정 정점의 검사용 거리는 도착점의 확정 거리로 둔다. */
static ll count_violations(int s, int t)
{
    ll bad = (dist[s] != 0), i;
    int u;

    for (u = 0; u < V; u++) {
        ll du = done[u] ? dist[u] : dist[t];
        for (i = first[u]; i < first[u + 1]; i++) {
            int v = arc[i].to;
            ll dv = done[v] ? dist[v] : dist[t];
            if (dv > du + arc[i].w)
                bad++;
        }
    }
    return bad;
}

static int read_coord(const char *s)
{
    char *end;
    long x = strtol(s, &end, 10);

    if (end == s || *end != '\0' || x < 0 || x >= side)
        die("행과 열은 0 이상 한 변 미만의 정수여야 합니다.");
    return (int)x;
}

int main(int argc, char **argv)
{
    int s, t, v, i, use_array = 0, stats = 0;
    int *path, len = 0;
    ll sum = 0;
    FILE *out;

    if (argc < 7)
        die("사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [--array] [--stats]");
    for (i = 7; i < argc; i++) {
        if (strcmp(argv[i], "--array") == 0)
            use_array = 1;
        else if (strcmp(argv[i], "--stats") == 0)
            stats = 1;
        else
            die("모르는 옵션입니다.");
    }
    load_city(argv[1]);
    s = read_coord(argv[2]) * side;
    s += read_coord(argv[3]);
    t = read_coord(argv[4]) * side;
    t += read_coord(argv[5]);

    dist = xmalloc((size_t)V * sizeof *dist);
    prev_v = xmalloc((size_t)V * sizeof *prev_v);
    done = calloc((size_t)V, 1);
    path = xmalloc((size_t)V * sizeof *path);
    if (done == NULL)
        die("메모리가 부족합니다.");
    for (v = 0; v < V; v++) {
        dist[v] = INF;
        prev_v[v] = -1;
    }
    dist[s] = 0;

    if (use_array)
        run_array(s, t);
    else
        run_heap(s, t);
    if (!done[t])
        die("도착점에 갈 수 없습니다.");

    /* 도착점에서 이전 정점을 거꾸로 따라가며 도로 시간을 다시 더한다. */
    for (v = t; v != -1; v = prev_v[v]) {
        path[len++] = v;
        if (prev_v[v] != -1) {
            ll k, best = INF;
            for (k = first[v]; k < first[v + 1]; k++)
                if (arc[k].to == prev_v[v] && arc[k].w < best)
                    best = arc[k].w;
            sum += best;
        }
    }
    if (path[len - 1] != s || sum != dist[t])
        die("경로 검사에 실패했습니다.");

    out = fopen(argv[6], "w");
    if (out == NULL)
        die("경로 파일을 만들 수 없습니다.");
    for (i = len - 1; i >= 0; i--)
        fprintf(out, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(out) != 0)
        die("경로 파일을 쓰지 못했습니다.");

    printf("%lld\n", dist[t]);

    if (stats) {
        fprintf(stderr, "확정한 정점 %lld, 경로의 교차로 %d\n", settled, len);
        if (!use_array)
            fprintf(stderr, "꺼낸 항목 %lld, 낡은 항목 %lld (%.2f%%)\n",
                    popped, stale, 100.0 * (double)stale / (double)popped);
        fprintf(stderr, "거리 조건을 어긴 도로 방향 %lld\n", count_violations(s, t));
    }

    free(path);
    free(done);
    free(prev_v);
    free(dist);
    free(arc);
    free(first);
    return 0;
}
