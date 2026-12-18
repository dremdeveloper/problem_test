/* 사용법: ./path 도시파일 출발행 출발열 도착행 도착열 경로파일 [--check]
 * --check를 붙이면 검사 결과와 낡은 항목 비율을 표준 오류로 출력합니다.
 * 정점이 1만 개 이하이면 배열에서 최솟값을 찾는 방식과도 대조합니다. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INF 0x3fffffffffffffffLL

typedef struct { long long d; int v; } Item;
typedef struct { Item *a; size_t size, cap; } Heap;

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1);

    if (p == NULL) {
        fprintf(stderr, "메모리가 부족합니다.\n");
        exit(1);
    }
    return p;
}

/* ---------- 최소 힙 ---------- */
static void heap_push(Heap *h, long long d, int v)
{
    size_t i;

    if (h->size == h->cap) {
        size_t cap = h->cap ? h->cap * 2 : 1024;
        Item *a = realloc(h->a, cap * sizeof(Item));
        if (a == NULL) {
            fprintf(stderr, "메모리가 부족합니다.\n");
            exit(1);
        }
        h->a = a;
        h->cap = cap;
    }
    i = h->size++;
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
    Item top = h->a[0], last = h->a[--h->size];
    size_t i = 0;

    for (;;) {
        size_t c = 2 * i + 1;
        if (c >= h->size)
            break;
        if (c + 1 < h->size && h->a[c + 1].d < h->a[c].d)
            c++;
        if (last.d <= h->a[c].d)
            break;
        h->a[i] = h->a[c];
        i = c;
    }
    if (h->size > 0)
        h->a[i] = last;
    return top;
}

/* ---------- 그래프 ---------- */
static int side, nv;
static int *first;          /* 정점 v의 이웃은 first[v] .. first[v+1]-1 */
static int *to, *wt;

static int read_int(FILE *f, int *out)
{
    int c = getc(f);
    long long x = 0;

    while (c == ' ' || c == '\n' || c == '\r' || c == '\t')
        c = getc(f);
    if (c < '0' || c > '9')
        return 0;
    while (c >= '0' && c <= '9') {
        x = x * 10 + (c - '0');
        if (x > 2147483647LL)
            return 0;
        c = getc(f);
    }
    *out = (int)x;
    return 1;
}

static int load_city(const char *name)
{
    FILE *f = fopen(name, "r");
    int m, i, *a, *b, *w, *pos;

    if (f == NULL)
        return 0;
    if (!read_int(f, &side) || !read_int(f, &nv) || !read_int(f, &m) ||
        side <= 0 || (long long)side * side != nv || m > 1000000000) {
        fclose(f);
        return 0;
    }
    a = xmalloc((size_t)m * sizeof(int));
    b = xmalloc((size_t)m * sizeof(int));
    w = xmalloc((size_t)m * sizeof(int));
    first = xmalloc(((size_t)nv + 1) * sizeof(int));
    memset(first, 0, ((size_t)nv + 1) * sizeof(int));
    for (i = 0; i < m; i++) {
        if (!read_int(f, &a[i]) || !read_int(f, &b[i]) || !read_int(f, &w[i]) ||
            a[i] >= nv || b[i] >= nv) {
            fclose(f);
            return 0;
        }
        first[a[i] + 1]++;
        first[b[i] + 1]++;
    }
    fclose(f);
    for (i = 0; i < nv; i++)
        first[i + 1] += first[i];
    to = xmalloc((size_t)m * 2 * sizeof(int));
    wt = xmalloc((size_t)m * 2 * sizeof(int));
    pos = xmalloc((size_t)nv * sizeof(int));
    memcpy(pos, first, (size_t)nv * sizeof(int));
    for (i = 0; i < m; i++) {
        to[pos[a[i]]] = b[i];
        wt[pos[a[i]]++] = w[i];
        to[pos[b[i]]] = a[i];
        wt[pos[b[i]]++] = w[i];
    }
    free(a); free(b); free(w); free(pos);
    return 1;
}

/* ---------- 다익스트라 ---------- */
static long long popped, stale;

static void dijkstra_heap(int s, int t, long long *d, int *prev, char *done)
{
    Heap h = {NULL, 0, 0};
    int v, e;

    for (v = 0; v < nv; v++) {
        d[v] = INF;
        prev[v] = -1;
        done[v] = 0;
    }
    d[s] = 0;
    heap_push(&h, 0, s);
    while (h.size > 0) {
        Item it = heap_pop(&h);

        popped++;
        if (done[it.v]) {       /* 이미 확정된 정점의 낡은 항목 */
            stale++;
            continue;
        }
        done[it.v] = 1;
        if (it.v == t)
            break;
        for (e = first[it.v]; e < first[it.v + 1]; e++) {
            long long nd = it.d + wt[e];
            if (nd < d[to[e]]) {
                d[to[e]] = nd;
                prev[to[e]] = it.v;
                heap_push(&h, nd, to[e]);
            }
        }
    }
    free(h.a);
}

static void dijkstra_array(int s, long long *d)
{
    char *done = xmalloc((size_t)nv);
    int v, e, step;

    memset(done, 0, (size_t)nv);
    for (v = 0; v < nv; v++)
        d[v] = INF;
    d[s] = 0;
    for (step = 0; step < nv; step++) {
        int u = -1;
        for (v = 0; v < nv; v++)
            if (!done[v] && d[v] < INF && (u < 0 || d[v] < d[u]))
                u = v;
        if (u < 0)
            break;
        done[u] = 1;
        for (e = first[u]; e < first[u + 1]; e++)
            if (d[u] + wt[e] < d[to[e]])
                d[to[e]] = d[u] + wt[e];
    }
    free(done);
}

static void run_checks(int s, int t, const long long *d, const int *prev,
                       const char *done)
{
    long long bad = 0, sum = 0, settled = 0;
    int u, v, e;

    /* 일찍 멈췄으므로 미확정 정점의 거리는 도착점의 거리로 봅니다. */
    for (u = 0; u < nv; u++) {
        long long du = done[u] ? d[u] : d[t];
        settled += done[u];
        for (e = first[u]; e < first[u + 1]; e++) {
            long long dv = done[to[e]] ? d[to[e]] : d[t];
            if (dv > du + wt[e])
                bad++;
        }
    }
    for (v = t; v != s; v = prev[v]) {
        int best = -1;
        for (e = first[v]; e < first[v + 1]; e++)
            if (to[e] == prev[v] && (best < 0 || wt[e] < best))
                best = wt[e];
        sum += best;
    }
    fprintf(stderr, "d(출발) = %lld, 부등식 위반 %lld, 경로 합 %lld, d(도착) %lld\n",
            d[s], bad, sum, d[t]);
    fprintf(stderr, "확정 %lld, 꺼낸 항목 %lld, 낡은 항목 %lld (%.2f%%)\n",
            settled, popped, stale, 100.0 * (double)stale / (double)popped);
    if (nv <= 10000) {
        long long *d2 = xmalloc((size_t)nv * sizeof(long long)), diff = 0;

        dijkstra_array(s, d2);
        for (v = 0; v < nv; v++)
            if (done[v] && d[v] != d2[v])
                diff++;
        fprintf(stderr, "배열 방식과 거리가 다른 정점 %lld\n", diff);
        free(d2);
    }
}

int main(int argc, char **argv)
{
    int r1, c1, r2, c2, s, t, v, len = 0, i;
    long long *d;
    int *prev, *path;
    char *done;
    FILE *out;

    if (argc < 7) {
        fprintf(stderr, "사용법: %s 도시파일 출발행 출발열 도착행 도착열 경로파일 [--check]\n",
                argv[0]);
        return 1;
    }
    if (!load_city(argv[1])) {
        fprintf(stderr, "도시 파일을 읽지 못했습니다.\n");
        return 1;
    }
    r1 = atoi(argv[2]); c1 = atoi(argv[3]);
    r2 = atoi(argv[4]); c2 = atoi(argv[5]);
    if (r1 < 0 || r1 >= side || c1 < 0 || c1 >= side ||
        r2 < 0 || r2 >= side || c2 < 0 || c2 >= side) {
        fprintf(stderr, "교차로 좌표가 도시를 벗어났습니다.\n");
        return 1;
    }
    s = r1 * side + c1;
    t = r2 * side + c2;

    d = xmalloc((size_t)nv * sizeof(long long));
    prev = xmalloc((size_t)nv * sizeof(int));
    path = xmalloc((size_t)nv * sizeof(int));
    done = xmalloc((size_t)nv);
    dijkstra_heap(s, t, d, prev, done);
    if (!done[t]) {
        fprintf(stderr, "도착점에 갈 수 없습니다.\n");
        return 1;
    }

    for (v = t; v != -1; v = prev[v])
        path[len++] = v;
    out = fopen(argv[6], "w");
    if (out == NULL) {
        fprintf(stderr, "경로 파일을 열지 못했습니다.\n");
        return 1;
    }
    for (i = len - 1; i >= 0; i--)
        fprintf(out, "%d %d\n", path[i] / side, path[i] % side);
    if (fclose(out) != 0) {
        fprintf(stderr, "경로 파일을 쓰지 못했습니다.\n");
        return 1;
    }
    printf("%lld\n", d[t]);

    if (argc > 7 && strcmp(argv[7], "--check") == 0)
        run_checks(s, t, d, prev, done);

    free(d); free(prev); free(path); free(done);
    free(first); free(to); free(wt);
    return 0;
}
