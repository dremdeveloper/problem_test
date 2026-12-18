/* 프로젝트 14: 2 x 2 큐브의 모든 상태를 너비 우선 탐색한다.
 *   ./cube htm     90도와 180도를 모두 한 번으로 센다
 *   ./cube qtm     90도만 한 번으로 센다
 *   ./cube check   회전표를 검증한다(24개 스티커 모델과 대조)
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 U, R, F만 돌린다.
 * 상태 번호 = (위치 순열 번호 0~5039) * 729 + (방향 번호 0~728) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PIECES 7
#define PERMS 5040
#define ORIS 729
#define STATES (PERMS * ORIS) /* 3,674,160 */
#define MOVES 3
#define UNSEEN 255

/* 위치 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB (7 DBL은 고정)
 * from[i]  : 회전한 뒤 위치 i에 오는 조각이 원래 있던 위치
 * twist[i] : 그때 더해지는 방향 */
static const int from[MOVES][PIECES] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}, /* F */
};
static const int twist[MOVES][PIECES] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0},
};

static uint8_t dist[STATES]; /* 방문 기록과 거리를 함께 저장: 3,674,160바이트 */
static uint16_t perm_move[MOVES][PERMS];
static uint16_t ori_move[MOVES][ORIS];

static int perm_rank(const int p[]) {
    int r = 0;
    for (int i = 0; i < PIECES; i++) {
        int smaller = 0;
        for (int j = i + 1; j < PIECES; j++) smaller += p[j] < p[i];
        r = r * (PIECES - i) + smaller;
    }
    return r;
}

static void perm_unrank(int r, int p[]) {
    int digit[PIECES], used[PIECES] = {0};
    for (int i = PIECES - 1; i >= 0; i--) {
        digit[i] = r % (PIECES - i);
        r /= PIECES - i;
    }
    for (int i = 0; i < PIECES; i++) {
        int k = digit[i], v = 0;
        while (used[v] || k > 0) {
            if (!used[v]) k--;
            v++;
        }
        used[v] = 1;
        p[i] = v;
    }
}

/* 방향의 합은 늘 3의 배수이므로 앞의 여섯 개만 적으면 된다. */
static int ori_rank(const int o[]) {
    int r = 0;
    for (int i = 0; i < PIECES - 1; i++) r = r * 3 + o[i];
    return r;
}

static void ori_unrank(int r, int o[]) {
    int sum = 0;
    for (int i = PIECES - 2; i >= 0; i--) {
        o[i] = r % 3;
        sum += o[i];
        r /= 3;
    }
    o[PIECES - 1] = (3 - sum % 3) % 3;
}

static void make_tables(void) {
    int a[PIECES], b[PIECES];
    for (int m = 0; m < MOVES; m++) {
        for (int r = 0; r < PERMS; r++) {
            perm_unrank(r, a);
            for (int i = 0; i < PIECES; i++) b[i] = a[from[m][i]];
            perm_move[m][r] = (uint16_t)perm_rank(b);
        }
        for (int r = 0; r < ORIS; r++) {
            ori_unrank(r, a);
            for (int i = 0; i < PIECES; i++) b[i] = (a[from[m][i]] + twist[m][i]) % 3;
            ori_move[m][r] = (uint16_t)ori_rank(b);
        }
    }
}

static int bfs(int half_turn_is_one) {
    uint32_t *queue = malloc((size_t)STATES * sizeof *queue); /* 14,696,640바이트 */
    if (queue == NULL) {
        fprintf(stderr, "대기열 메모리 부족\n");
        return 1;
    }
    long count[UNSEEN + 1] = {0};
    int last = 0;
    int head = 0, tail = 0;
    memset(dist, UNSEEN, sizeof dist);
    dist[0] = 0; /* 완성 상태: 항등 순열(0번), 방향 모두 0(0번) */
    queue[tail++] = 0;
    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        count[d]++;
        last = d;
        for (int m = 0; m < MOVES; m++) {
            int p = (int)(s / ORIS), o = (int)(s % ORIS);
            for (int turn = 1; turn <= 3; turn++) {
                p = perm_move[m][p];
                o = ori_move[m][o];
                if (turn == 2 && !half_turn_is_one) continue;
                uint32_t t = (uint32_t)p * ORIS + (uint32_t)o;
                if (dist[t] == UNSEEN) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = t;
                }
            }
        }
    }
    free(queue);
    for (int d = 0; d <= last; d++) printf("%d %ld\n", d, count[d]);
    return 0;
}

/* ---- 여기부터 검증용 스티커 모델. from과 twist를 쓰지 않는다. ---- */

enum { U, R, F, D, L, B };
static const int normal[6][3] = {
    {0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1},
};
/* 위치마다 스티커가 붙은 면. 위아래 면부터 시계 방향으로 적는다. */
static const int face_at[8][3] = {
    {U, R, F}, {U, F, L}, {U, L, B}, {U, B, R},
    {D, F, R}, {D, L, F}, {D, R, B}, {D, B, L},
};

/* 바깥에서 볼 때 시계 방향 90도 회전 */
static void rotate(int m, const int v[3], int w[3]) {
    int x = v[0], y = v[1], z = v[2];
    if (m == 0) { w[0] = -z; w[1] = y; w[2] = x; }      /* U: 앞 -> 왼쪽 */
    else if (m == 1) { w[0] = x; w[1] = z; w[2] = -y; } /* R: 앞 -> 위 */
    else { w[0] = y; w[1] = -x; w[2] = z; }             /* F: 위 -> 오른쪽 */
}

static void corner_of(int pos, int c[3]) {
    for (int a = 0; a < 3; a++) {
        c[a] = 0;
        for (int k = 0; k < 3; k++) c[a] += normal[face_at[pos][k]][a];
    }
}

static int same3(const int a[3], const int b[3]) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

/* to[i]: 회전 m에서 스티커 자리 i의 스티커가 옮겨 가는 자리 */
static void sticker_map(int m, int to[24]) {
    static const int axis[MOVES] = {1, 0, 2};
    for (int i = 0; i < 24; i++) {
        int c[3], c2[3], n2[3];
        corner_of(i / 3, c);
        to[i] = i;
        if (c[axis[m]] != 1) continue;
        rotate(m, c, c2);
        rotate(m, normal[face_at[i / 3][i % 3]], n2);
        for (int j = 0; j < 24; j++) {
            int cj[3];
            corner_of(j / 3, cj);
            if (same3(cj, c2) && same3(normal[face_at[j / 3][j % 3]], n2)) to[i] = j;
        }
    }
}

static void paint(int s, int color[24]) {
    int p[PIECES], o[PIECES];
    perm_unrank(s / ORIS, p);
    ori_unrank(s % ORIS, o);
    for (int i = 0; i < PIECES; i++)
        for (int k = 0; k < 3; k++) color[i * 3 + (k + o[i]) % 3] = face_at[p[i]][k];
    for (int k = 0; k < 3; k++) color[21 + k] = face_at[7][k];
}

static int step(int s, int m) {
    return perm_move[m][s / ORIS] * ORIS + ori_move[m][s % ORIS];
}

static int check(void) {
    long bad_round = 0, bad_four = 0, bad_inverse = 0, bad_sticker = 0;
    int to[MOVES][24], a[PIECES];
    for (int m = 0; m < MOVES; m++) sticker_map(m, to[m]);
    for (int r = 0; r < PERMS; r++) {
        perm_unrank(r, a);
        bad_round += perm_rank(a) != r;
    }
    for (int r = 0; r < ORIS; r++) {
        ori_unrank(r, a);
        bad_round += ori_rank(a) != r;
    }
    for (int s = 0; s < STATES; s++) {
        int before[24];
        paint(s, before);
        for (int m = 0; m < MOVES; m++) {
            int moved[24], expect[24], undone[24];
            int t = step(s, m);
            paint(t, expect);
            for (int i = 0; i < 24; i++) moved[to[m][i]] = before[i];
            bad_sticker += memcmp(moved, expect, sizeof moved) != 0;
            /* 역회전: 스티커는 거꾸로 옮기고, 조각 표는 세 번 더 돌린다 */
            for (int i = 0; i < 24; i++) undone[i] = expect[to[m][i]];
            bad_inverse += memcmp(undone, before, sizeof undone) != 0;
            bad_four += step(step(step(t, m), m), m) != s;
        }
    }
    printf("번호 왕복 오류 %ld\n네 번 회전 오류 %ld\n역회전 오류 %ld\n스티커 대조 오류 %ld\n",
           bad_round, bad_four, bad_inverse, bad_sticker);
    return bad_round || bad_four || bad_inverse || bad_sticker;
}

int main(int argc, char **argv) {
    if (argc == 2) {
        make_tables();
        if (strcmp(argv[1], "htm") == 0) return bfs(1);
        if (strcmp(argv[1], "qtm") == 0) return bfs(0);
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
