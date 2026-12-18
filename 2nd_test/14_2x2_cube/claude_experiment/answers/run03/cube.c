/* 프로젝트 14: 2x2 큐브의 거리별 상태 수
 *   ./cube htm    180도 돌리기도 한 번으로 센다
 *   ./cube qtm    90도 돌리기만 한 번으로 센다
 *   ./cube check  회전 정의와 번호 매기기를 24개 스티커 모델과 대조한다
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 윗면(U), 오른쪽 면(R), 앞면(F)만 돌린다.
 * 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB (7 DBL은 고정)
 * 상태 번호 = 순열 번호(0..5039) * 729 + 방향 번호(0..728) */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NPERM 5040
#define NORI 729
#define NSTATE (NPERM * NORI) /* 3,674,160 */
#define UNSEEN 15

/* 시계 방향 90도: i번 자리에는 MP[g][i]번 자리에 있던 조각이 오고 방향이 MO[g][i]만큼 돈다 */
static const int MP[3][7] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}, /* F */
};
static const int MO[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0},
};

static uint16_t perm_move[3][NPERM];
static uint16_t ori_move[3][NORI];
static uint8_t dist4[NSTATE / 2]; /* 상태마다 4비트. 방문 기록을 겸한다. 1,837,080바이트 */
static uint32_t queue[NSTATE];    /* 탐색 대기열 14,696,640바이트(제한에서 제외) */

/* ---------- 번호 매기기 ---------- */
static int rank_perm(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++) smaller += p[j] < p[i];
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void unrank_perm(int r, int p[7]) {
    int digit[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        digit[i] = r % (7 - i);
        r /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int left = digit[i], v = 0;
        for (;; v++) {
            if (used[v]) continue;
            if (left == 0) break;
            left--;
        }
        used[v] = 1;
        p[i] = v;
    }
}

static int rank_ori(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void unrank_ori(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3; /* 방향의 합은 늘 3의 배수다 */
}

/* ---------- 조각 모델의 회전 ---------- */
static void turn(int g, const int p[7], const int o[7], int np[7], int no[7]) {
    for (int i = 0; i < 7; i++) {
        np[i] = p[MP[g][i]];
        no[i] = (o[MP[g][i]] + MO[g][i]) % 3;
    }
}

static void build_tables(void) {
    int p[7], o[7], np[7], no[7];
    const int zero[7] = {0};
    for (int g = 0; g < 3; g++) {
        for (int r = 0; r < NPERM; r++) {
            unrank_perm(r, p);
            turn(g, p, zero, np, no);
            perm_move[g][r] = (uint16_t)rank_perm(np);
        }
        unrank_perm(0, p);
        for (int r = 0; r < NORI; r++) {
            unrank_ori(r, o);
            turn(g, p, o, np, no);
            ori_move[g][r] = (uint16_t)rank_ori(no);
        }
    }
}

/* ---------- 너비 우선 탐색 ---------- */
static int get_dist(uint32_t s) {
    return (dist4[s >> 1] >> ((s & 1) * 4)) & 15;
}

static void set_dist(uint32_t s, int d) {
    int shift = (int)(s & 1) * 4;
    dist4[s >> 1] = (uint8_t)((dist4[s >> 1] & ~(15 << shift)) | (d << shift));
}

static int search(int half_turn_is_one) {
    long count[UNSEEN] = {0};
    uint32_t head = 0, tail = 0;
    int last = 0;

    memset(dist4, 0xFF, sizeof dist4);
    set_dist(0, 0);
    queue[tail++] = 0;
    while (head < tail) {
        uint32_t s = queue[head++];
        int d = get_dist(s);
        count[d]++;
        last = d;
        for (int g = 0; g < 3; g++) {
            int p = (int)(s / NORI), o = (int)(s % NORI);
            for (int quarter = 1; quarter <= 3; quarter++) {
                p = perm_move[g][p];
                o = ori_move[g][o];
                if (quarter == 2 && !half_turn_is_one) continue;
                uint32_t t = (uint32_t)p * NORI + (uint32_t)o;
                if (get_dist(t) != UNSEEN) continue;
                if (d + 1 >= UNSEEN) {
                    fprintf(stderr, "거리가 4비트에 들어가지 않습니다\n");
                    return 1;
                }
                set_dist(t, d + 1);
                queue[tail++] = t;
            }
        }
    }
    for (int d = 0; d <= last; d++) printf("%d %ld\n", d, count[d]);
    if (tail != NSTATE) {
        fprintf(stderr, "상태 수가 %d이 아니라 %u입니다\n", NSTATE, (unsigned)tail);
        return 1;
    }
    return 0;
}

/* ---------- 별개로 만든 24개 스티커 모델 ----------
 * 축: 오른쪽 +x, 위 +y, 앞 +z. 스티커는 (조각의 좌표, 바라보는 방향)이다.
 * 회전은 좌표를 돌려서 구하므로 MP, MO를 쓰지 않는다. */
enum { U, R, F, D, L, B };
static const int DIR[6][3] = {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}};
/* 자리마다 위/아래 스티커부터 시계 방향으로 적은 면 */
static const int FACE[8][3] = {{U, R, F}, {U, F, L}, {U, L, B}, {U, B, R},
                               {D, F, R}, {D, L, F}, {D, R, B}, {D, B, L}};

static void rotate_vec(int g, const int v[3], int w[3]) {
    if (g == 0) { w[0] = -v[2]; w[1] = v[1]; w[2] = v[0]; }       /* U: 앞 -> 왼쪽 */
    else if (g == 1) { w[0] = v[0]; w[1] = v[2]; w[2] = -v[1]; }  /* R: 앞 -> 위 */
    else { w[0] = v[1]; w[1] = -v[0]; w[2] = v[2]; }              /* F: 위 -> 오른쪽 */
}

static void corner_pos(int c, int v[3]) {
    for (int a = 0; a < 3; a++)
        v[a] = DIR[FACE[c][0]][a] + DIR[FACE[c][1]][a] + DIR[FACE[c][2]][a];
}

static int find_sticker(const int pos[3], const int dir[3]) {
    for (int c = 0; c < 8; c++) {
        int v[3];
        corner_pos(c, v);
        if (memcmp(v, pos, sizeof v) != 0) continue;
        for (int k = 0; k < 3; k++)
            if (memcmp(DIR[FACE[c][k]], dir, sizeof v) == 0) return 3 * c + k;
    }
    return -1;
}

static void render(const int p[7], const int o[7], int color[24]) {
    for (int i = 0; i < 8; i++) {
        int cubie = i < 7 ? p[i] : 7, twist = i < 7 ? o[i] : 0;
        for (int k = 0; k < 3; k++) color[3 * i + (k + twist) % 3] = FACE[cubie][k];
    }
}

static int check(void) {
    static const int AXIS[3] = {1, 0, 2}; /* U는 y, R은 x, F는 z가 +1인 층 */
    int dest[3][24];
    long bad_rank = 0, bad_sticker = 0, bad_four = 0, bad_inverse = 0;

    for (int g = 0; g < 3; g++)
        for (int c = 0; c < 8; c++)
            for (int k = 0; k < 3; k++) {
                int pos[3], npos[3], ndir[3];
                corner_pos(c, pos);
                dest[g][3 * c + k] = 3 * c + k;
                if (pos[AXIS[g]] != 1) continue;
                rotate_vec(g, pos, npos);
                rotate_vec(g, DIR[FACE[c][k]], ndir);
                int t = find_sticker(npos, ndir);
                if (t < 0) {
                    printf("스티커 모델 오류\n");
                    return 1;
                }
                dest[g][3 * c + k] = t;
            }

    for (int s = 0; s < NSTATE; s++) {
        int p[7], o[7], before[24];
        unrank_perm(s / NORI, p);
        unrank_ori(s % NORI, o);
        if (rank_perm(p) * NORI + rank_ori(o) != s) bad_rank++;
        render(p, o, before);
        for (int g = 0; g < 3; g++) {
            int np[7], no[7], moved[24], drawn[24];
            turn(g, p, o, np, no);
            for (int i = 0; i < 24; i++) moved[dest[g][i]] = before[i];
            render(np, no, drawn);
            if (memcmp(moved, drawn, sizeof moved) != 0) bad_sticker++;

            /* 회전 직후 역회전: 조각 모델의 식을 거꾸로 적용한다 */
            int bp[7], bo[7];
            for (int i = 0; i < 7; i++) {
                bp[MP[g][i]] = np[i];
                bo[MP[g][i]] = (no[i] + 3 - MO[g][i]) % 3;
            }
            if (memcmp(bp, p, sizeof bp) != 0 || memcmp(bo, o, sizeof bo) != 0) bad_inverse++;

            int a = s / NORI, b = s % NORI;
            for (int q = 0; q < 4; q++) {
                a = perm_move[g][a];
                b = ori_move[g][b];
            }
            if (a * NORI + b != s) bad_four++;
        }
    }
    printf("번호 왕복 오류 %ld\n스티커 불일치 %ld\n역회전 오류 %ld\n네 번 회전 오류 %ld\n",
           bad_rank, bad_sticker, bad_inverse, bad_four);
    return bad_rank || bad_sticker || bad_inverse || bad_four;
}

int main(int argc, char **argv) {
    build_tables();
    if (argc == 2 && strcmp(argv[1], "htm") == 0) return search(1);
    if (argc == 2 && strcmp(argv[1], "qtm") == 0) return search(0);
    if (argc == 2 && strcmp(argv[1], "check") == 0) return check();
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
