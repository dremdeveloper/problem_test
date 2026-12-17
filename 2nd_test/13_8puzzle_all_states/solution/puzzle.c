/* 문제 13 2차 풀이: 레머 코드 번호 + 1바이트 거리 배열 + 원형 대기열(QCAP칸).
 * 실행: ./puzzle          거리 분포(ans13.txt 꼴)
 *       ./puzzle --info   메모리, 번호 왕복, 홀짝성, 가장 먼 배치와 최단 이동
 * 일부러 넣는 오류: -DWRAP(행 경계에서 좌우로 넘어감) */
#include <stdio.h>
#include <string.h>
#ifndef QCAP
#define QCAP 32768
#endif
#define F9 362880
static signed char dist[F9];
static int q[QCAP];
static const int F[9] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

static int rankp(const int *p) {
    int r = 0;
    for (int i = 0; i < 9; i++) {
        int c = 0;
        for (int j = i + 1; j < 9; j++)
            c += p[j] < p[i];
        r += c * F[i];
    }
    return r;
}

static void unrank(int r, int *p) {
    int u[9];
    for (int i = 0; i < 9; i++)
        u[i] = i;
    for (int i = 0, n = 9; i < 9; i++, n--) {
        int k = r / F[i];
        r %= F[i];
        p[i] = u[k];
        for (int j = k; j < n - 1; j++)
            u[j] = u[j + 1];
    }
}

static int nb(const int *p, int out[4]) {
    int z = 0;
    while (p[z])
        z++;
    int k = 0, D[4] = {-3, 3, -1, 1};
    for (int d = 0; d < 4; d++) {
        int t = z + D[d];
        if (t < 0 || t > 8)
            continue;
#ifndef WRAP
        if (d > 1 && t / 3 != z / 3)
            continue;
#endif
        int c[9];
        memcpy(c, p, sizeof c);
        c[z] = c[t];
        c[t] = 0;
        out[k++] = rankp(c);
    }
    return k;
}

int main(int a, char **v) {
    (void)v;
    int s[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0}, p[9], o[4];
    memset(dist, -1, sizeof dist);
    int root = rankp(s), h = 0, t = 0, n = 1, peak = 1, seen = 1;
    dist[root] = 0;
    q[t++] = root;
    int cnt[64] = {0}, mx = 0;
    while (n) {
        int u = q[h];
        h = (h + 1) % QCAP;
        n--;
        cnt[(int)dist[u]]++;
        if (dist[u] > mx)
            mx = dist[u];
        unrank(u, p);
        int k = nb(p, o);
        for (int i = 0; i < k; i++)
            if (dist[o[i]] < 0) {
                dist[o[i]] = (signed char)(dist[u] + 1);
                if (n == QCAP) {
                    puts("대기열 넘침");
                    return 1;
                }
                q[t] = o[i];
                t = (t + 1) % QCAP;
                n++;
                seen++;
                if (n > peak)
                    peak = n;
            }
    }
    if (a == 1) {
        for (int i = 0; i <= mx; i++)
            printf("%d %d\n", i, cnt[i]);
        return 0;
    }
    int rt = 0, par = 0, back = 0;
    for (int r = 0; r < F9; r++) {
        unrank(r, p);
        rt += rankp(p) != r;
        int inv = 0;
        for (int i = 0; i < 9; i++)
            for (int j = i + 1; j < 9; j++)
                inv += p[i] && p[j] && p[i] > p[j];
        par += (inv % 2 == 0) != (dist[r] >= 0);
        int k = nb(p, o);
        for (int i = 0; i < k; i++) {
            int w[9], oo[4], f = 0;
            unrank(o[i], w);
            int kk = nb(w, oo);
            for (int j = 0; j < kk; j++)
                f |= oo[j] == r;
            back += !f;
        }
    }
    printf("방문 %d, 최장 %d, 대기열 최대 사용 %d칸(확보 %d칸)\n거리 배열 %zu + 대기열 %zu = %zu바이트\n번호 "
           "왕복 실패 %d, 홀짝성과 방문이 다른 배치 %d, 되돌리기 실패 %d\n",
           seen, mx, peak, QCAP, sizeof dist, sizeof q, sizeof dist + sizeof q, rt, par, back);
    for (int r = 0; r < F9; r++)
        if (dist[r] == mx) {
            unrank(r, p);
            printf("가장 먼 배치 %d%d%d/%d%d%d/%d%d%d, 움직일 조각:", p[0], p[1], p[2], p[3], p[4], p[5],
                   p[6], p[7], p[8]);
            int u = r;
            while (dist[u]) {
                unrank(u, p);
                int z = 0;
                while (p[z])
                    z++;
                int k = nb(p, o);
                for (int i = 0; i < k; i++)
                    if (dist[o[i]] == dist[u] - 1) {
                        int w[9];
                        unrank(o[i], w);
                        printf(" %d", w[z]);
                        u = o[i];
                        break;
                    }
            }
            puts("");
        }
}
