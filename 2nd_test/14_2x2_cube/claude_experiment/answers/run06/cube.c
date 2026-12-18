/* 2 x 2 큐브의 최장 거리
 *   ./cube htm    180도도 한 번으로 셀 때의 '거리 개수'
 *   ./cube qtm    90도만 한 번으로 셀 때의 '거리 개수'
 *   ./cube check  번호 왕복, 네 번 회전, 역회전, 스티커 모델과의 일치 검사
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 U, R, F만 돌린다.
 * 상태 번호 = 위치 순열 번호(0~5039) * 729 + 방향 번호(0~728) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NPERM 5040
#define NORI 729
#define NSTATE (NPERM * NORI) /* 3,674,160 */

/* 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB (7 DBL은 고정)
 * 회전 m 뒤 자리 i에는 FROM[m][i]에 있던 조각이 오고 방향이 TWIST[m][i]만큼 더해진다 */
static const int FROM[3][7] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}  /* F */
};
static const int TWIST[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0}
};

static uint16_t permMove[3][NPERM];
static uint16_t oriMove[3][NORI];

static int permRank(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int c = 0;
        for (int j = i + 1; j < 7; j++) c += p[j] < p[i];
        r = r * (7 - i) + c;
    }
    return r;
}

static void permUnrank(int r, int p[7]) {
    int d[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        d[i] = r % (7 - i);
        r /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int c = d[i], v = 0;
        for (;; v++) {
            if (used[v]) continue;
            if (c == 0) break;
            c--;
        }
        used[v] = 1;
        p[i] = v;
    }
}

static int oriRank(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void oriUnrank(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3; /* 방향의 합은 늘 3의 배수 */
}

static void buildTables(void) {
    int a[7], b[7];
    for (int m = 0; m < 3; m++) {
        for (int r = 0; r < NPERM; r++) {
            permUnrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = a[FROM[m][i]];
            permMove[m][r] = (uint16_t)permRank(b);
        }
        for (int r = 0; r < NORI; r++) {
            oriUnrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = (a[FROM[m][i]] + TWIST[m][i]) % 3;
            oriMove[m][r] = (uint16_t)oriRank(b);
        }
    }
}

static int bfs(int htm) {
    uint8_t *dist = malloc(NSTATE);                       /* 3,674,160바이트 */
    uint32_t *queue = malloc(NSTATE * sizeof(uint32_t));  /* 14,696,640바이트 */
    if (!dist || !queue) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }
    memset(dist, 0xFF, NSTATE); /* 0xFF = 방문하지 않음 */

    long count[64] = {0};
    int head = 0, tail = 0, maxDist = 0;
    dist[0] = 0; /* 완성 상태의 번호는 0 */
    queue[tail++] = 0;
    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        count[d]++;
        if (d > maxDist) maxDist = d;
        for (int m = 0; m < 3; m++) {
            int p = (int)(s / NORI), o = (int)(s % NORI);
            for (int t = 1; t <= 3; t++) { /* 90도, 180도, 270도 */
                p = permMove[m][p];
                o = oriMove[m][o];
                if (t == 2 && !htm) continue;
                uint32_t n = (uint32_t)p * NORI + (uint32_t)o;
                if (dist[n] == 0xFF) {
                    dist[n] = (uint8_t)(d + 1);
                    queue[tail++] = n;
                }
            }
        }
    }
    for (int d = 0; d <= maxDist; d++) printf("%d %ld\n", d, count[d]);
    fprintf(stderr, "합계 %d (기대값 %d)\n", tail, NSTATE);
    free(dist);
    free(queue);
    return tail == NSTATE ? 0 : 1;
}

/* ---- 회전표와 따로 만든 스티커 24개 모델 ----
 * 각 스티커를 조각의 좌표와 바깥쪽 방향으로 나타내고 좌표를 직접 돌린다.
 * x는 오른쪽, y는 위, z는 앞 */
enum { FU, FR, FF, FD, FL, FB };
static const int NORMAL[6][3] = {
    {0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}
};
/* 자리마다 스티커 세 면. 첫 면은 U나 D, 나머지는 시계 방향 */
static const int CORNER[8][3] = {
    {FU, FR, FF}, {FU, FF, FL}, {FU, FL, FB}, {FU, FB, FR},
    {FD, FF, FR}, {FD, FL, FF}, {FD, FR, FB}, {FD, FB, FL}
};

static void cornerPos(int c, int v[3]) {
    for (int a = 0; a < 3; a++)
        v[a] = NORMAL[CORNER[c][0]][a] + NORMAL[CORNER[c][1]][a] + NORMAL[CORNER[c][2]][a];
}

/* 면을 바깥에서 볼 때 시계 방향으로 90도 */
static void rotate(int m, int v[3]) {
    int x = v[0], y = v[1], z = v[2];
    if (m == 0)      { v[0] = -z; v[1] = y;  v[2] = x; }  /* U: 앞 -> 왼쪽 */
    else if (m == 1) { v[0] = x;  v[1] = z;  v[2] = -y; } /* R: 위 -> 뒤 */
    else             { v[0] = y;  v[1] = -x; v[2] = z; }  /* F: 위 -> 오른쪽 */
}

static int same(const int a[3], const int b[3]) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

static void buildStickerMove(int m, int to[24]) {
    for (int s = 0; s < 24; s++) {
        int pos[3], nor[3];
        cornerPos(s / 3, pos);
        memcpy(nor, NORMAL[CORNER[s / 3][s % 3]], sizeof nor);
        int onLayer = (m == 0) ? pos[1] == 1 : (m == 1) ? pos[0] == 1 : pos[2] == 1;
        if (onLayer) {
            rotate(m, pos);
            rotate(m, nor);
        }
        to[s] = -1;
        for (int t = 0; t < 24; t++) {
            int q[3];
            cornerPos(t / 3, q);
            if (same(pos, q) && same(nor, NORMAL[CORNER[t / 3][t % 3]])) to[s] = t;
        }
    }
}

static void paint(int p, int o, int color[24]) {
    int cp[7], co[7];
    permUnrank(p, cp);
    oriUnrank(o, co);
    for (int i = 0; i < 8; i++) {
        int piece = i < 7 ? cp[i] : 7, tw = i < 7 ? co[i] : 0;
        for (int k = 0; k < 3; k++) color[i * 3 + (k + tw) % 3] = CORNER[piece][k];
    }
}

static int check(void) {
    long bad = 0;
    int v[7];
    for (int r = 0; r < NPERM; r++) { permUnrank(r, v); bad += permRank(v) != r; }
    for (int r = 0; r < NORI; r++) { oriUnrank(r, v); bad += oriRank(v) != r; }
    printf("번호 왕복 오류 %ld\n", bad);

    long bad4 = 0, badInv = 0;
    for (int m = 0; m < 3; m++) {
        int inv[7], itw[7], a[7], b[7], c[7];
        for (int i = 0; i < 7; i++) {
            inv[FROM[m][i]] = i;
            itw[FROM[m][i]] = (3 - TWIST[m][i]) % 3;
        }
        for (int r = 0; r < NPERM; r++) {
            int x = r;
            for (int t = 0; t < 4; t++) x = permMove[m][x];
            bad4 += x != r;
            permUnrank(permMove[m][r], a);
            for (int i = 0; i < 7; i++) b[i] = a[inv[i]];
            badInv += permRank(b) != r;
        }
        for (int r = 0; r < NORI; r++) {
            int x = r;
            for (int t = 0; t < 4; t++) x = oriMove[m][x];
            bad4 += x != r;
            oriUnrank(oriMove[m][r], a);
            for (int i = 0; i < 7; i++) c[i] = (a[inv[i]] + itw[i]) % 3;
            badInv += oriRank(c) != r;
        }
    }
    printf("네 번 회전 오류 %ld\n", bad4);
    printf("역회전 오류 %ld\n", badInv);

    long badSticker = 0;
    for (int m = 0; m < 3; m++) {
        int to[24], before[24], expect[24], after[24];
        buildStickerMove(m, to);
        for (int p = 0; p < NPERM; p++) {
            for (int o = 0; o < NORI; o++) {
                paint(p, o, before);
                for (int s = 0; s < 24; s++) expect[to[s]] = before[s];
                paint(permMove[m][p], oriMove[m][o], after);
                badSticker += memcmp(expect, after, sizeof after) != 0;
            }
        }
    }
    printf("스티커 모델 불일치 %ld\n", badSticker);
    return (bad || bad4 || badInv || badSticker) ? 1 : 0;
}

int main(int argc, char **argv) {
    buildTables();
    if (argc == 2 && strcmp(argv[1], "htm") == 0) return bfs(1);
    if (argc == 2 && strcmp(argv[1], "qtm") == 0) return bfs(0);
    if (argc == 2 && strcmp(argv[1], "check") == 0) return check();
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
