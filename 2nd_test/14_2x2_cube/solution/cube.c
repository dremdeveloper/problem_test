/* 문제 14 2차 풀이. 조각 모델(번호 3,674,160개)로 탐색하고, 3차원 좌표를 돌려 만든 스티커 24개 모델과 대조합니다.
 * 실행: ./cube htm | ./cube qtm   거리 분포(ans14_*.txt 꼴)
 *       ./cube --check            같은 회전 4번, 번호 왕복, 역회전, 스티커 모델 대조, 메모리
 *       ./cube --mutants          회전 정의를 일부러 틀리게 바꿔 어떤 검사에 걸리는지 표로 출력 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NS 3674160

typedef struct {
    int p[8], o[8];
} S;

/* 자리: 0 URF 1 UFL 2 ULB 3 UBR 4 DFR 5 DLF 6 DBL(고정) 7 DRB */
static int FR[3][8] = {{3, 0, 1, 2, 4, 5, 6, 7}, {4, 1, 2, 0, 7, 5, 6, 3}, {1, 5, 2, 3, 0, 4, 6, 7}};
static int TW[3][8] = {{0}, {2, 0, 0, 1, 1, 0, 0, 2}, {1, 2, 0, 0, 2, 1, 0, 0}};

static S turn(S a, int f) {
    S b;
    for (int i = 0; i < 8; i++) {
        b.p[i] = a.p[FR[f][i]];
        b.o[i] = (a.o[FR[f][i]] + TW[f][i]) % 3;
    }
    return b;
}

static S times(S a, int f, int t) {
    while (t--)
        a = turn(a, f);
    return a;
}

static const int Z[7] = {0, 1, 2, 3, 4, 5, 7}, F[7] = {720, 120, 24, 6, 2, 1, 1};

static int enc(const S *a) {
    int q[7], r = 0, o = 0;
    for (int i = 0; i < 7; i++) {
        q[i] = a->p[Z[i]];
        if (q[i] == 7)
            q[i] = 6;
    }
    for (int i = 0; i < 7; i++) {
        int c = 0;
        for (int j = i + 1; j < 7; j++)
            c += q[j] < q[i];
        r += c * F[i];
    }
    for (int i = 0; i < 6; i++)
        o = o * 3 + a->o[Z[i]];
    return r * 729 + o;
}

static S dec(int x) {
    S a;
    int r = x / 729, o = x % 729, u[7] = {0, 1, 2, 3, 4, 5, 7}, s = 0;
    for (int i = 0, n = 7; i < 7; i++, n--) {
        int k = r / F[i];
        r %= F[i];
        a.p[Z[i]] = u[k];
        for (int j = k; j < n - 1; j++)
            u[j] = u[j + 1];
    }
    for (int i = 5; i >= 0; i--) {
        a.o[Z[i]] = o % 3;
        s += o % 3;
        o /= 3;
    }
    a.o[7] = (3 - s % 3) % 3;
    a.p[6] = 6;
    a.o[6] = 0;
    return a;
}

static signed char D[NS];
static int *Q;
static int peak;

static int bfs(int htm, int *cnt) {
    if (!Q)
        Q = malloc(sizeof(int) * NS);
    memset(D, -1, NS);
    S s;
    for (int i = 0; i < 8; i++)
        s.p[i] = i, s.o[i] = 0;
    int h = 0, t = 0;
    peak = 1;
    memset(cnt, 0, sizeof(int) * 32);
    D[enc(&s)] = 0;
    Q[t++] = enc(&s);
    while (h < t) {
        if (t - h > peak)
            peak = t - h;
        int x = Q[h++];
        cnt[(int)D[x]]++;
        S a = dec(x);
        for (int f = 0; f < 3; f++) {
            S b = a;
            for (int k = 1; k <= 3; k++) {
                b = turn(b, f);
                if (k == 2 && !htm)
                    continue;
                int y = enc(&b);
                if (y >= 0 && y < NS && D[y] < 0 && D[x] < 30) {
                    D[y] = (signed char)(D[x] + 1);
                    Q[t++] = y;
                }
            }
        }
    }
    return t;
}

/* ---- 스티커 모델: 스티커마다 (꼭짓점 좌표, 붙은 축)을 3차원에서 돌림 ---- */
static const int P[8][3] = {{1, 1, 1},  {-1, 1, 1},  {-1, 1, -1},  {1, 1, -1},
                            {1, -1, 1}, {-1, -1, 1}, {-1, -1, -1}, {1, -1, -1}};
static int MAP[3][24]; /* MAP[f][새 스티커 자리] = 옛 스티커 자리 (자리 = 꼭짓점*3+축) */

static void build(void) {
    for (int f = 0; f < 3; f++) {
        int ax = f == 0 ? 1 : f == 1 ? 0 : 2, u = (ax + 1) % 3, v = (ax + 2) % 3;
        for (int c = 0; c < 8; c++)
            for (int a = 0; a < 3; a++) {
                int from = c * 3 + a, q[3] = {P[c][0], P[c][1], P[c][2]}, na = a;
                if (P[c][ax] == 1) { /* 축 바깥에서 보아 시계 방향: u->-v, v->u */
                    int qu = q[u], qv = q[v];
                    q[u] = qv;
                    q[v] = -qu;
                    na = a == u ? v : a == v ? u : a;
                }
                int d = 0;
                while (memcmp(P[d], q, sizeof q))
                    d++;
                MAP[f][d * 3 + na] = from;
            }
    }
}

/* 꼭짓점 c의 스티커 축을 y축부터 시계 방향으로 늘어놓은 순서 */
static void order(int c, int o[3]) {
    int s = P[c][0] * P[c][1] * P[c][2];
    o[0] = 1;
    o[1] = s > 0 ? 0 : 2;
    o[2] = s > 0 ? 2 : 0;
}

static void stick(const S *a, int *st) {
    for (int i = 0; i < 8; i++) {
        int oi[3], op[3];
        order(i, oi);
        order(a->p[i], op);
        for (int k = 0; k < 3; k++)
            st[i * 3 + oi[(k + a->o[i]) % 3]] = a->p[i] * 3 + op[k];
    }
}

static int sticker_bad(int T) {
    build();
    unsigned long long r = 5;
    int bad = 0;
    for (int t = 0; t < T; t++) {
        r ^= r << 13;
        r ^= r >> 7;
        r ^= r << 17;
        S a = dec((int)(r % NS));
        int x[24], y[24], z[24];
        stick(&a, x);
        for (int f = 0; f < 3; f++) {
            S b = turn(a, f);
            stick(&b, y);
            for (int i = 0; i < 24; i++)
                z[i] = x[MAP[f][i]];
            bad += memcmp(y, z, sizeof y) != 0;
        }
    }
    return bad;
}

static int same(S a, S b) {
    return !memcmp(&a, &b, sizeof a);
}

static int four(void) {
    S s;
    for (int i = 0; i < 8; i++)
        s.p[i] = i, s.o[i] = 0;
    int bad = 0;
    for (int f = 0; f < 3; f++)
        bad += !same(times(s, f, 4), s) || same(times(s, f, 1), s) || same(times(s, f, 2), s);
    return bad;
}

int main(int a, char **v) {
    int c[32];
    if (a < 2)
        return 2;
    if (!strcmp(v[1], "htm") || !strcmp(v[1], "qtm")) {
        bfs(v[1][0] == 'h', c);
        for (int i = 0; i < 32 && c[i]; i++)
            printf("%d %d\n", i, c[i]);
        return 0;
    }
    if (!strcmp(v[1], "--check")) {
        int rt = 0, inv = 0;
        for (int x = 0; x < NS; x++) {
            S s = dec(x);
            rt += enc(&s) != x;
            for (int f = 0; f < 3; f++)
                inv += !same(times(turn(s, f), f, 3), s);
        }
        printf("번호 왕복 실패 %d, 회전 뒤 역회전 실패 %d, 같은 회전 4번 실패 %d, 스티커 모델과 다른 회전 "
               "%d/300000\n",
               rt, inv, four(), sticker_bad(100000));
        int n = bfs(1, c);
        printf("거리 배열 %zu바이트, HTM 방문 %d, 대기열 최대 %d칸", sizeof D, n, peak);
        n = bfs(0, c);
        printf(", QTM 방문 %d, 대기열 최대 %d칸\n", n, peak);
        return 0;
    }
    int F0[3][8], T0[3][8];
    memcpy(F0, FR, sizeof FR);
    memcpy(T0, TW, sizeof TW);
    int ref[2][32];
    bfs(1, ref[0]);
    bfs(0, ref[1]);
    const char *nm[7] = {"R의 방향 변화를 모두 0으로",
                         "F의 방향 변화를 모두 0으로",
                         "R과 F의 방향 변화를 모두 0으로",
                         "R의 방향 변화 1과 2를 맞바꿈",
                         "R 방향 변화를 자리 하나씩 밀기",
                         "R을 반시계 방향으로 정의",
                         "F가 세 자리만 돌림"};
    printf("| 틀리게 바꾼 곳 | 4번 | 상태 수 | HTM 최장(개수) | HTM 분포 | QTM 분포 | 스티커 "
           "|\n|---|---|---|---|---|---|---|\n");
    for (int m = 0; m < 7; m++) {
        memcpy(FR, F0, sizeof FR);
        memcpy(TW, T0, sizeof TW);
        if (m == 0 || m == 2)
            memset(TW[1], 0, sizeof TW[1]);
        if (m == 1 || m == 2)
            memset(TW[2], 0, sizeof TW[2]);
        if (m == 3)
            for (int i = 0; i < 8; i++)
                TW[1][i] = (3 - TW[1][i]) % 3;
        if (m == 4) {
            int w[8] = {1, 0, 0, 1, 2, 0, 0, 2};
            memcpy(TW[1], w, sizeof w);
        }
        if (m == 5) {
            for (int i = 0; i < 8; i++) {
                FR[1][F0[1][i]] = i;
                TW[1][F0[1][i]] = (3 - T0[1][i]) % 3;
            }
        }
        if (m == 6) {
            int w[8] = {1, 4, 2, 3, 0, 5, 6, 7}, z[8] = {1, 1, 0, 0, 1, 0, 0, 0};
            memcpy(FR[2], w, sizeof w);
            memcpy(TW[2], z, sizeof z);
        }
        int n = bfs(1, c), mx = 31;
        while (mx && !c[mx])
            mx--;
        int h = !memcmp(c, ref[0], sizeof c), e = c[mx];
        bfs(0, c);
        int q = !memcmp(c, ref[1], sizeof c);
        printf("| %s | %s | %d %s | %d (%d) | %s | %s | %s |\n", nm[m], four() ? "걸림" : "통과", n,
               n == NS ? "통과" : "걸림", mx, e, h ? "통과" : "걸림", q ? "통과" : "걸림",
               sticker_bad(2000) ? "걸림" : "통과");
    }
}
