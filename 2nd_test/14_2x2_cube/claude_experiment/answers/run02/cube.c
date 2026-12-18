/* 프로젝트 14 2x2 큐브의 최장 거리
 *   ./cube htm    180도 돌리기도 한 번
 *   ./cube qtm    90도 돌리기만 한 번
 *   ./cube check  모델 검증(스티커 모델과 대조, 일부러 틀린 회전 포함)
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 U, R, F만 돌린다.
 * 방문과 거리는 dist 배열 하나(3,674,160바이트)에 함께 둔다. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NPERM 5040
#define NORI 729
#define NSTATE (NPERM * NORI) /* 3,674,160 */
#define UNSEEN 255

typedef struct {
    uint8_t cp[7]; /* 자리 i에 있는 조각 */
    uint8_t co[7]; /* 그 조각의 비틀림 0, 1, 2 */
} Cube;

/* 자리 번호: URF 0, UFL 1, ULB 2, UBR 3, DFR 4, DLF 5, DRB 6 (DBL은 고정)
 * 회전 뒤 자리 i에는 cp[i] 자리에 있던 조각이 co[i]만큼 더 비틀려 온다. */
static Cube turn[3] = {
    {{3, 0, 1, 2, 4, 5, 6}, {0, 0, 0, 0, 0, 0, 0}}, /* U */
    {{4, 1, 2, 0, 6, 5, 3}, {2, 0, 0, 1, 1, 0, 2}}, /* R */
    {{1, 5, 2, 3, 0, 4, 6}, {1, 2, 0, 0, 2, 1, 0}}, /* F */
};

static uint16_t permMove[3][NPERM], oriMove[3][NORI];
static uint8_t dist[NSTATE];

/* ---------- 번호 매기기 ---------- */
static int rankPerm(const uint8_t p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void unrankPerm(int r, uint8_t p[7]) {
    int digit[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        digit[i] = r % (7 - i);
        r /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int k = digit[i], v = 0;
        for (;; v++) {
            if (used[v]) continue;
            if (k == 0) break;
            k--;
        }
        used[v] = 1;
        p[i] = (uint8_t)v;
    }
}

/* 비틀림의 합은 늘 3의 배수이므로 앞 여섯 개만 적는다 */
static int rankOri(const uint8_t o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void unrankOri(int r, uint8_t o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = (uint8_t)(r % 3);
        sum += o[i];
        r /= 3;
    }
    o[6] = (uint8_t)((3 - sum % 3) % 3);
}

static int rankCube(const Cube *c) {
    return rankPerm(c->cp) * NORI + rankOri(c->co);
}

static void unrankCube(int s, Cube *c) {
    unrankPerm(s / NORI, c->cp);
    unrankOri(s % NORI, c->co);
}

static void applyTurn(const Cube *c, const Cube *t, Cube *out) {
    for (int i = 0; i < 7; i++) {
        out->cp[i] = c->cp[t->cp[i]];
        out->co[i] = (uint8_t)((c->co[t->cp[i]] + t->co[i]) % 3);
    }
}

static void buildTables(void) {
    Cube c, d;
    for (int f = 0; f < 3; f++) {
        unrankOri(0, c.co);
        for (int p = 0; p < NPERM; p++) {
            unrankPerm(p, c.cp);
            applyTurn(&c, &turn[f], &d);
            permMove[f][p] = (uint16_t)rankPerm(d.cp);
        }
        unrankPerm(0, c.cp);
        for (int o = 0; o < NORI; o++) {
            unrankOri(o, c.co);
            applyTurn(&c, &turn[f], &d);
            oriMove[f][o] = (uint16_t)rankOri(d.co);
        }
    }
}

/* ---------- 너비 우선 탐색 ---------- */
/* 찾은 상태 수를 돌려주고 count[거리]를 채운다 */
static int bfs(int halfTurn, int count[UNSEEN]) {
    int32_t *queue = malloc((size_t)NSTATE * sizeof *queue);
    if (queue == NULL) {
        fprintf(stderr, "메모리가 모자랍니다.\n");
        exit(1);
    }
    memset(dist, UNSEEN, sizeof dist);
    memset(count, 0, UNSEEN * sizeof count[0]);
    int head = 0, tail = 0;
    dist[0] = 0; /* 완성 상태의 번호는 0이다 */
    queue[tail++] = 0;
    while (head < tail) {
        int s = queue[head++];
        int d = dist[s];
        count[d]++;
        for (int f = 0; f < 3; f++) {
            int p = s / NORI, o = s % NORI;
            for (int k = 1; k <= 3; k++) {
                p = permMove[f][p];
                o = oriMove[f][o];
                if (k == 2 && !halfTurn) continue;
                int t = p * NORI + o;
                if (dist[t] == UNSEEN) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = t;
                }
            }
        }
    }
    free(queue);
    return tail;
}

/* ---------- 검증용 스티커 모델 ----------
 * 조각 회전표를 쓰지 않고 좌표(x 오른쪽, y 위, z 앞)를 90도 돌려서 만든다.
 * 스티커 번호 = 꼭짓점 번호(x, y, z가 양수이면 1, 2, 4를 더함) * 3 + 붙은 면의 축 */
enum { U, R, F, D, L, B };
static const int faceAxis[6] = {1, 0, 2, 1, 0, 2};

/* 조각마다 위아래 면부터 시계 방향으로 본 세 면, 마지막은 고정한 DBL */
static const int cornerFace[8][3] = {
    {U, R, F}, {U, F, L}, {U, L, B}, {U, B, R},
    {D, F, R}, {D, L, F}, {D, R, B}, {D, B, L},
};

static int stickerId(int corner, int n) {
    int code = 0;
    for (int k = 0; k < 3; k++) {
        int face = cornerFace[corner][k];
        if (face < D) code |= 1 << faceAxis[face]; /* U, R, F는 양의 방향 */
    }
    return code * 3 + faceAxis[cornerFace[corner][n]];
}

static void toStickers(const Cube *c, uint8_t color[24]) {
    for (int i = 0; i < 8; i++) {
        int piece = i < 7 ? c->cp[i] : 7;
        int twist = i < 7 ? c->co[i] : 0;
        for (int n = 0; n < 3; n++)
            color[stickerId(i, (n + twist) % 3)] = (uint8_t)cornerFace[piece][n];
    }
}

static void rotate(int face, const int v[3], int out[3]) {
    int x = v[0], y = v[1], z = v[2];
    if (face == U) { out[0] = -z; out[1] = y; out[2] = x; }        /* 앞 -> 왼쪽 */
    else if (face == R) { out[0] = x; out[1] = z; out[2] = -y; }   /* 앞 -> 위 */
    else { out[0] = y; out[1] = -x; out[2] = z; }                  /* 위 -> 오른쪽 */
}

static int stickerGoesTo(int face, int id) {
    int axis = id % 3, code = id / 3;
    int pos[3], normal[3] = {0, 0, 0}, newPos[3], newNormal[3];
    for (int k = 0; k < 3; k++) pos[k] = (code >> k & 1) ? 1 : -1;
    if (pos[faceAxis[face]] != 1) return id; /* 돌리는 면에 없다 */
    normal[axis] = pos[axis];
    rotate(face, pos, newPos);
    rotate(face, normal, newNormal);
    int newCode = 0, newAxis = 0;
    for (int k = 0; k < 3; k++) {
        if (newPos[k] == 1) newCode |= 1 << k;
        if (newNormal[k] != 0) newAxis = k;
    }
    return newCode * 3 + newAxis;
}

static void report(const char *name, int ok) {
    printf("  %s: %s\n", name, ok ? "통과" : "실패");
}

static void check(const char *title) {
    static int count[UNSEEN];
    int goes[3][24];
    int roundTrip = 1, four = 1, inverse = 1, sticker = 1;

    buildTables();
    for (int f = 0; f < 3; f++)
        for (int id = 0; id < 24; id++) goes[f][id] = stickerGoesTo(f, id);

    for (int s = 0; s < NSTATE; s++) {
        Cube c, d;
        uint8_t before[24], moved[24], after[24];
        unrankCube(s, &c);
        if (rankCube(&c) != s) roundTrip = 0;
        toStickers(&c, before);
        for (int f = 0; f < 3; f++) {
            /* 스티커 모델과 조각 모델을 한 번씩 돌려 비교한다 */
            applyTurn(&c, &turn[f], &d);
            toStickers(&d, after);
            for (int id = 0; id < 24; id++) moved[goes[f][id]] = before[id];
            if (memcmp(moved, after, 24) != 0) sticker = 0;

            /* 회전표로 네 번 돌리기, 한 번 돌린 뒤 역회전(표에서 거꾸로 찾기) */
            int p = s / NORI, o = s % NORI;
            int t = permMove[f][p] * NORI + oriMove[f][o];
            if (rankCube(&d) != t) sticker = 0;
            Cube e;
            unrankCube(t, &e);
            Cube back;
            for (int i = 0; i < 7; i++) {
                int from = turn[f].cp[i];
                back.cp[from] = e.cp[i];
                back.co[from] = (uint8_t)((e.co[i] + 3 - turn[f].co[i]) % 3);
            }
            if (rankCube(&back) != s) inverse = 0;
            for (int k = 0; k < 4; k++) {
                p = permMove[f][p];
                o = oriMove[f][o];
            }
            if (p * NORI + o != s) four = 0;
        }
    }
    int total = bfs(1, count);
    printf("%s\n", title);
    printf("  전체 상태 수: %d (%s)\n", total, total == NSTATE ? "통과" : "실패");
    report("같은 회전 네 번", four);
    report("번호 왕복", roundTrip);
    report("회전 뒤 역회전", inverse);
    report("스티커 모델과 대조", sticker);
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "check") == 0) {
        Cube good = turn[1];
        check("바른 회전");
        memset(turn[1].co, 0, sizeof turn[1].co);
        check("돌연변이 1: R의 비틀림을 모두 0으로");
        turn[1] = good;
        /* R의 반대 방향 회전을 R이라고 적는다 */
        for (int i = 0; i < 7; i++) {
            turn[1].cp[good.cp[i]] = (uint8_t)i;
            turn[1].co[good.cp[i]] = (uint8_t)((3 - good.co[i]) % 3);
        }
        check("돌연변이 2: R을 반대 방향으로");
        turn[1] = good;
        return 0;
    }
    int half;
    if (argc == 2 && strcmp(argv[1], "htm") == 0) half = 1;
    else if (argc == 2 && strcmp(argv[1], "qtm") == 0) half = 0;
    else {
        fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
        return 1;
    }
    static int count[UNSEEN];
    buildTables();
    int total = bfs(half, count);
    for (int d = 0; d < UNSEEN && count[d] > 0; d++) printf("%d %d\n", d, count[d]);
    if (total != NSTATE) {
        fprintf(stderr, "상태 수가 다릅니다: %d\n", total);
        return 1;
    }
    return 0;
}
