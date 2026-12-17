/* 문제 16 2차 풀이. 인접 리스트와 직접 만든 최소 힙. 도시는 확인 도구의 city16.h로 만들되 탐색 코드는 따로 작성.
 * 실행: ./engine path 파일 [sr sc tr tc [한변 [최소시간]]]   경로를 check16 꼴로 저장
 *       ./engine stats                                 배열·힙 시간, 낡은 항목, 모든 도로의 거리 부등식
 *       ./engine astar                                 A* 확정 정점 수와 찾은 시간 */
#include "../check/city16.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct {
    int f, v;
} It;

static It *H;
static int hn;

static void push(int f, int v) {
    int i = ++hn;
    while (i > 1 && H[i / 2].f > f) {
        H[i] = H[i / 2];
        i /= 2;
    }
    H[i].f = f;
    H[i].v = v;
}

static It pop(void) {
    It r = H[1], x = H[hn--];
    int i = 1;
    while (2 * i <= hn) {
        int c = 2 * i;
        if (c < hn && H[c + 1].f < H[c].f)
            c++;
        if (H[c].f >= x.f)
            break;
        H[i] = H[c];
        i = c;
    }
    H[i] = x;
    return r;
}

static int *D, *P, *G;
static char *done;
static long long pops, stale, looks, settled;

static int h(int v, int t, int lo, int tenth) {
    return (int)((long long)(abs(v / city_side - t / city_side) + abs(v % city_side - t % city_side)) * lo *
                 tenth / 10);
}

static int run(int s, int t, int stop, int lo, int tenth, int skip) {
    for (int i = 0; i < city_V; i++)
        D[i] = 1 << 29, P[i] = -1;
    memset(done, 0, (size_t)city_V);
    hn = 0;
    pops = stale = looks = settled = 0;
    D[s] = 0;
    push(h(s, t, lo, tenth), s);
    while (hn) {
        It x = pop();
        pops++;
        if (done[x.v]) {
            stale++;
            if (skip)
                continue;
        } else
            settled++;
        done[x.v] = 1;
        if (stop && x.v == t)
            break;
        for (int e = city_first[x.v]; e >= 0; e = city_next[e]) {
            looks++;
            int y = city_to[e], n = D[x.v] + city_w[e];
            if (n < D[y]) {
                D[y] = n;
                P[y] = x.v;
                push(n + h(y, t, lo, tenth), y);
            }
        }
    }
    return D[t];
}

static double arr(int s, double lim) {
    for (int i = 0; i < city_V; i++)
        D[i] = 1 << 29;
    memset(done, 0, (size_t)city_V);
    D[s] = 0;
    clock_t a = clock();
    for (int k = 0; k < city_V; k++) {
        int u = -1;
        for (int i = 0; i < city_V; i++)
            if (!done[i] && (u < 0 || D[i] < D[u]))
                u = i;
        done[u] = 1;
        for (int e = city_first[u]; e >= 0; e = city_next[e])
            if (D[u] + city_w[e] < D[city_to[e]])
                D[city_to[e]] = D[u] + city_w[e];
        if (k % 64 == 0 && (double)(clock() - a) / CLOCKS_PER_SEC > lim)
            return -1;
    }
    return (double)(clock() - a) / CLOCKS_PER_SEC;
}

static void setup(int side, int lo) {
    build_city(side, lo, 0);
    size_t n = (size_t)city_V;
    H = malloc(sizeof(It) * (4 * n + 2));
    D = malloc(4 * n);
    P = malloc(4 * n);
    G = malloc(4 * n);
    done = malloc(n);
}

int main(int c, char **v) {
    if (c > 2 && !strcmp(v[1], "path")) {
        int side = c > 7 ? atoi(v[7]) : 1000, lo = c > 8 ? atoi(v[8]) : 1;
        setup(side, lo);
        int s = 0, t = city_V - 1;
        if (c > 6) {
            s = atoi(v[3]) * side + atoi(v[4]);
            t = atoi(v[5]) * side + atoi(v[6]);
        }
        run(s, t, 0, 0, 0, 1);
        int n = 0;
        for (int x = t; x >= 0; x = P[x])
            G[n++] = x;
        FILE *f = fopen(v[2], "w");
        for (int i = n - 1; i >= 0; i--)
            fprintf(f, "%d %d\n", G[i] / side, G[i] % side);
        fclose(f);
        printf("최단 시간 %d, 교차로 %d개\n", D[t], n);
        return 0;
    }
    if (c > 1 && !strcmp(v[1], "stats")) {
        int S[4] = {30, 100, 316, 1000};
        for (int i = 0; i < 4; i++) {
            setup(S[i], 1);
            double a = arr(0, 2.0);
            memcpy(G, D, 4u * (size_t)city_V);
            clock_t q = clock();
            run(0, city_V - 1, 0, 0, 0, 1);
            double b = (double)(clock() - q) / CLOCKS_PER_SEC;
            printf("정점 %d: 배열 ", city_V);
            if (a < 0)
                printf("2초 넘어 중단");
            else
                printf("%.3f초(거리 %s)", a, memcmp(G, D, 4u * (size_t)city_V) ? "다름" : "같음");
            printf(", 힙 %.3f초, 꺼낸 항목 중 낡은 항목 %.1f%%\n", b, 100.0 * stale / pops);
            if (i == 3) {
                long long l1 = looks;
                double y = 0;
                for (int e = 0; e < city_E; e++)
                    if (D[city_to[e]] > D[city_to[e ^ 1]] + city_w[e])
                        y++;
                printf("  모든 도로에서 거리 부등식 위반 %.0f건, 이웃 살핌 %lld번", y, l1);
                q = clock();
                run(0, city_V - 1, 0, 0, 0, 0);
                printf(", 건너뛰지 않으면 %lld번(%.3f초)\n", looks, (double)(clock() - q) / CLOCKS_PER_SEC);
            }
        }
        return 0;
    }
    int L[2] = {1, 50};
    int X[2][4] = {{0, 0, 999, 999}, {250, 250, 750, 750}};
    for (int l = 0; l < 2; l++) {
        setup(1000, L[l]);
        for (int p = 0; p < 2; p++) {
            int s = X[p][0] * 1000 + X[p][1], t = X[p][2] * 1000 + X[p][3], b = run(s, t, 1, 0, 0, 1);
            long long d = settled;
            printf("도로 %d~100 (%d,%d)->(%d,%d): 최단 %d, 다익스트라 확정 %lld", L[l], X[p][0], X[p][1],
                   X[p][2], X[p][3], b, d);
            int W[3] = {10, 15, 20};
            for (int w = 0; w < 3; w++) {
                int r = run(s, t, 1, L[l], W[w], 1);
                printf(" | x%.1f: %.1f%%, 시간 %d", W[w] / 10.0, 100.0 * settled / d, r);
            }
            puts("");
        }
    }
}
