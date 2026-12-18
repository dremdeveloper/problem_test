/* 프로젝트 14: 2 x 2 큐브 전체 상태의 너비 우선 탐색
 *   ./cube htm    180도 돌리기도 한 번으로 센다
 *   ./cube qtm    90도 돌리기만 한 번으로 센다
 *   ./cube check  번호 왕복, 네 번 회전, 역회전, 스티커 모델과의 일치를 검사한다
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 윗면 U, 오른쪽 면 R, 앞면 F만 돌린다.
 * 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB, (7 DBL 고정)
 * 거리 배열은 상태마다 1바이트, 3,674,160바이트이며 방문 표시를 겸한다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NPERM 5040
#define NORI 729
#define NSTATE (NPERM * NORI)
#define UNSEEN 255

/* 시계 방향 90도: i번 자리에 SRC[m][i]번 자리의 조각이 오고 방향에 TWIST[m][i]를 더한다 */
static const int SRC[3][7] = {
    {3, 0, 1, 2, 4, 5, 6},   /* U */
    {4, 1, 2, 0, 6, 5, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6}    /* F */
};
static const int TWIST[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0}
};

static uint16_t permMove[3][NPERM];
static uint16_t oriMove[3][NORI];
static uint8_t dist[NSTATE];

/* ---- 번호 매기기 ---- */
static int permRank(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void permUnrank(int r, int p[7]) {
    int digit[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        digit[i] = r % (7 - i);
        r /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int d = digit[i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (d == 0) {
                p[i] = v;
                used[v] = 1;
                break;
            }
            d--;
        }
    }
}

/* 앞 여섯 조각의 방향만 세 진법으로 적는다. 일곱째는 합이 3의 배수가 되게 정해진다 */
static int oriRank(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void oriUnrank(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        sum += o[i];
        r /= 3;
    }
    o[6] = (3 - sum % 3) % 3;
}

static void buildTables(void) {
    int a[7], b[7];
    for (int m = 0; m < 3; m++) {
        for (int r = 0; r < NPERM; r++) {
            permUnrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = a[SRC[m][i]];
            permMove[m][r] = (uint16_t)permRank(b);
        }
        for (int r = 0; r < NORI; r++) {
            oriUnrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = (a[SRC[m][i]] + TWIST[m][i]) % 3;
            oriMove[m][r] = (uint16_t)oriRank(b);
        }
    }
}

static int turn(int m, int s) {
    return permMove[m][s / NORI] * NORI + oriMove[m][s % NORI];
}

/* ---- 너비 우선 탐색 ---- */
static int search(int halfTurnIsOne) {
    uint32_t *queue = malloc((size_t)NSTATE * sizeof *queue);
    if (queue == NULL) {
        fprintf(stderr, "out of memory\n");
        return 1;
    }
    memset(dist, UNSEEN, sizeof dist);

    long count[UNSEEN] = {0};
    int head = 0, tail = 0, maxDist = 0;
    queue[tail++] = 0;                  /* 완성 상태의 번호는 0 */
    dist[0] = 0;
    while (head < tail) {
        int cur = (int)queue[head++];
        int d = dist[cur];
        count[d]++;
        maxDist = d;
        for (int m = 0; m < 3; m++) {
            int s = cur;
            for (int t = 1; t <= 3; t++) {          /* 90, 180, 270도 */
                s = turn(m, s);
                if (t == 2 && !halfTurnIsOne) continue;
                if (dist[s] == UNSEEN) {
                    dist[s] = (uint8_t)(d + 1);
                    queue[tail++] = (uint32_t)s;
                }
            }
        }
    }
    for (int d = 0; d <= maxDist; d++) printf("%d %ld\n", d, count[d]);
    fprintf(stderr, "states %d, distance array %zu bytes, queue %zu bytes\n",
            tail, sizeof dist, (size_t)NSTATE * sizeof *queue);
    free(queue);
    return tail == NSTATE ? 0 : 1;
}

/* ---- 검사: 좌표를 돌려 만든 24개 스티커 모델 ---- */
typedef struct { int x, y, z; } Vec;

/* x는 오른쪽, y는 위, z는 앞. 자리마다 스티커 세 장을 위/아랫면부터 시계 방향으로 적는다 */
static const char FACES[8][4] = {"URF", "UFL", "ULB", "UBR", "DFR", "DLF", "DRB", "DBL"};

static Vec faceVec(char c) {
    Vec v = {0, 0, 0};
    if (c == 'R') v.x = 1;
    if (c == 'L') v.x = -1;
    if (c == 'U') v.y = 1;
    if (c == 'D') v.y = -1;
    if (c == 'F') v.z = 1;
    if (c == 'B') v.z = -1;
    return v;
}

static Vec cornerVec(int c) {
    Vec sum = {0, 0, 0};
    for (int k = 0; k < 3; k++) {
        Vec v = faceVec(FACES[c][k]);
        sum.x += v.x;
        sum.y += v.y;
        sum.z += v.z;
    }
    return sum;
}

/* 그 면을 바라보고 시계 방향으로 90도 */
static Vec rotate(int m, Vec v) {
    Vec r;
    if (m == 0) { r.x = -v.z; r.y = v.y; r.z = v.x; }        /* U: 앞 -> 왼쪽 */
    else if (m == 1) { r.x = v.x; r.y = v.z; r.z = -v.y; }   /* R: 앞 -> 위 */
    else { r.x = v.y; r.y = -v.x; r.z = v.z; }               /* F: 위 -> 오른쪽 */
    return r;
}

static int same(Vec a, Vec b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

/* to[s]: 돌리기 전 s번 칸의 스티커가 가는 칸 */
static void stickerTurn(int m, int to[24]) {
    for (int s = 0; s < 24; s++) {
        Vec pos = cornerVec(s / 3), nor = faceVec(FACES[s / 3][s % 3]);
        int moves = (m == 0 && pos.y == 1) || (m == 1 && pos.x == 1) || (m == 2 && pos.z == 1);
        to[s] = s;
        if (!moves) continue;
        pos = rotate(m, pos);
        nor = rotate(m, nor);
        for (int t = 0; t < 24; t++)
            if (same(cornerVec(t / 3), pos) && same(faceVec(FACES[t / 3][t % 3]), nor)) to[s] = t;
    }
}

/* 상태 번호를 스티커 24장(서로 다른 이름표)으로 펼친다 */
static void toStickers(int s, int st[24]) {
    int p[7], o[7];
    permUnrank(s / NORI, p);
    oriUnrank(s % NORI, o);
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < 3; k++) st[3 * i + (k + o[i]) % 3] = 3 * p[i] + k;
    for (int k = 0; k < 3; k++) st[21 + k] = 21 + k;
}

static int check(void) {
    int to[3][24];
    long badIndex = 0, badFour = 0, badInverse = 0, badSticker = 0;
    for (int m = 0; m < 3; m++) stickerTurn(m, to[m]);

    for (int s = 0; s < NSTATE; s++) {
        int p[7], o[7], before[24], after[24], moved[24];
        permUnrank(s / NORI, p);
        oriUnrank(s % NORI, o);
        if (permRank(p) * NORI + oriRank(o) != s) badIndex++;
        toStickers(s, before);
        for (int m = 0; m < 3; m++) {
            int t = turn(m, s);
            toStickers(t, after);
            for (int k = 0; k < 24; k++) moved[to[m][k]] = before[k];
            if (memcmp(moved, after, sizeof moved) != 0) badSticker++;

            /* 역회전은 SRC, TWIST를 직접 거꾸로 적용한다 */
            int q[7], w[7], p0[7], o0[7];
            permUnrank(t / NORI, q);
            oriUnrank(t % NORI, w);
            for (int i = 0; i < 7; i++) {
                p0[SRC[m][i]] = q[i];
                o0[SRC[m][i]] = (w[i] - TWIST[m][i] + 3) % 3;
            }
            if (permRank(p0) * NORI + oriRank(o0) != s) badInverse++;
            if (turn(m, turn(m, turn(m, t))) != s) badFour++;
        }
    }
    printf("index round trip errors: %ld\n", badIndex);
    printf("four turns errors: %ld\n", badFour);
    printf("inverse turn errors: %ld\n", badInverse);
    printf("sticker model errors: %ld\n", badSticker);
    return badIndex || badFour || badInverse || badSticker;
}

int main(int argc, char *argv[]) {
    if (argc == 2) {
        buildTables();
        if (strcmp(argv[1], "htm") == 0) return search(1);
        if (strcmp(argv[1], "qtm") == 0) return search(0);
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "usage: %s htm|qtm|check\n", argv[0]);
    return 2;
}
