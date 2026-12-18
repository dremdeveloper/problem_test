/* 프로젝트 14: 2 x 2 큐브 너비 우선 탐색
 *   ./cube htm    180도도 1회
 *   ./cube qtm    90도만 1회
 *   ./cube check  번호 왕복, 네 번 회전, 역회전, 스티커 모델 대조
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 U, R, F만 돌린다.
 * 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB, (7 DBL 고정)
 * 방향: 조각의 윗면/아랫면 색이 자리의 첫 스티커에서 시계 방향으로 몇 칸 갔는가. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PERMS 5040
#define ORIS 729
#define STATES (PERMS * ORIS) /* 3,674,160 */
#define UNSEEN 255

/* 시계 방향 90도: i번 자리에 from[i]번 자리의 조각이 twist[i]만큼 돌아서 온다. */
static const int from[3][7] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}  /* F */
};
static const int twist[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0}
};

static uint16_t permMove[PERMS][3];
static uint16_t oriMove[ORIS][3];
static uint8_t dist[STATES]; /* 거리와 방문 기록을 겸한다: 3,674,160바이트 */

static int rankPerm(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void unrankPerm(int r, int p[7]) {
    int digit[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        digit[i] = r % (7 - i);
        r /= 7 - i;
    }
    for (int i = 0; i < 7; i++) {
        int k = digit[i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (k == 0) {
                p[i] = v;
                used[v] = 1;
                break;
            }
            k--;
        }
    }
}

/* 방향 합은 늘 3의 배수이므로 앞의 여섯 개만 번호에 쓴다. */
static int rankOri(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void unrankOri(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3;
}

static void buildMoves(void) {
    int a[7], b[7];
    for (int r = 0; r < PERMS; r++) {
        unrankPerm(r, a);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 7; i++) b[i] = a[from[m][i]];
            permMove[r][m] = (uint16_t)rankPerm(b);
        }
    }
    for (int r = 0; r < ORIS; r++) {
        unrankOri(r, a);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 7; i++) b[i] = (a[from[m][i]] + twist[m][i]) % 3;
            oriMove[r][m] = (uint16_t)rankOri(b);
        }
    }
}

static int search(int halfTurnIsOne) {
    uint32_t *queue = malloc((size_t)STATES * sizeof *queue);
    if (queue == NULL) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }
    memset(dist, UNSEEN, sizeof dist);
    int head = 0, tail = 0;
    long count[UNSEEN] = {0};
    int last = 0;

    dist[0] = 0; /* 완성 상태의 번호는 0 */
    queue[tail++] = 0;
    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        count[d]++;
        last = d;
        for (int m = 0; m < 3; m++) {
            int p = (int)(s / ORIS), o = (int)(s % ORIS);
            for (int turns = 1; turns <= 3; turns++) {
                p = permMove[p][m];
                o = oriMove[o][m];
                if (turns == 2 && !halfTurnIsOne) continue;
                uint32_t t = (uint32_t)(p * ORIS + o);
                if (dist[t] == UNSEEN) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = t;
                }
            }
        }
    }
    for (int d = 0; d <= last; d++) printf("%d %ld\n", d, count[d]);
    fprintf(stderr, "합계 %d (기대 %d), 거리 배열 %zu바이트, 대기열 %zu바이트\n",
            tail, STATES, sizeof dist, (size_t)STATES * sizeof *queue);
    free(queue);
    return tail == STATES ? 0 : 1;
}

/* ---- 여기부터는 검사용. 위의 from, twist를 쓰지 않는 스티커 모델이다. ----
 * 좌표는 x 오른쪽, y 위, z 앞. 스티커는 (자리 좌표, 바깥을 보는 방향)으로 나타낸다. */
static const int cornerPos[8][3] = {
    {1, 1, 1}, {-1, 1, 1}, {-1, 1, -1}, {1, 1, -1},
    {1, -1, 1}, {-1, -1, 1}, {1, -1, -1}, {-1, -1, -1}
};
/* 자리마다 세 스티커의 면을 윗면/아랫면부터 시계 방향으로 적었다. */
static const char cornerFace[8][4] = {"URF", "UFL", "ULB", "UBR", "DFR", "DLF", "DRB", "DBL"};

static void faceDir(char f, int v[3]) {
    v[0] = (f == 'R') - (f == 'L');
    v[1] = (f == 'U') - (f == 'D');
    v[2] = (f == 'F') - (f == 'B');
}

/* 바깥에서 보아 시계 방향 90도 */
static void rotate(int m, const int v[3], int w[3]) {
    int x = v[0], y = v[1], z = v[2];
    if (m == 0) { w[0] = -z; w[1] = y; w[2] = x; }       /* U */
    else if (m == 1) { w[0] = x; w[1] = z; w[2] = -y; }  /* R */
    else { w[0] = y; w[1] = -x; w[2] = z; }              /* F */
}

static int findSticker(const int pos[3], const int dir[3]) {
    for (int c = 0; c < 8; c++) {
        if (memcmp(pos, cornerPos[c], sizeof cornerPos[c]) != 0) continue;
        for (int k = 0; k < 3; k++) {
            int v[3];
            faceDir(cornerFace[c][k], v);
            if (memcmp(v, dir, sizeof v) == 0) return c * 3 + k;
        }
    }
    return -1;
}

static void toStickers(int s, int st[24]) {
    int p[7], o[7];
    unrankPerm(s / ORIS, p);
    unrankOri(s % ORIS, o);
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < 3; k++)
            st[i * 3 + (k + o[i]) % 3] = p[i] * 3 + k;
    for (int k = 0; k < 3; k++) st[21 + k] = 21 + k;
}

static int applyMove(int s, int m) {
    return permMove[s / ORIS][m] * ORIS + oriMove[s % ORIS][m];
}

static int check(void) {
    int dest[3][24];
    static const int axis[3] = {1, 0, 2}; /* U는 y, R은 x, F는 z가 1인 층 */
    for (int m = 0; m < 3; m++) {
        for (int i = 0; i < 24; i++) {
            int dir[3], pos2[3], dir2[3];
            const int *pos = cornerPos[i / 3];
            dest[m][i] = i;
            if (pos[axis[m]] != 1) continue;
            faceDir(cornerFace[i / 3][i % 3], dir);
            rotate(m, pos, pos2);
            rotate(m, dir, dir2);
            dest[m][i] = findSticker(pos2, dir2);
            if (dest[m][i] < 0) {
                puts("스티커 회전 정의 오류");
                return 1;
            }
        }
    }

    long badRank = 0, badFour = 0, badInverse = 0, badSticker = 0;
    for (int s = 0; s < STATES; s++) {
        int p[7], o[7], before[24];
        unrankPerm(s / ORIS, p);
        unrankOri(s % ORIS, o);
        if (rankPerm(p) * ORIS + rankOri(o) != s) badRank++;
        toStickers(s, before);
        for (int m = 0; m < 3; m++) {
            int one = applyMove(s, m);
            int four = applyMove(applyMove(applyMove(one, m), m), m);
            if (four != s) badFour++;

            int after[24], moved[24], back[24];
            toStickers(one, after);
            for (int i = 0; i < 24; i++) moved[dest[m][i]] = before[i];
            if (memcmp(after, moved, sizeof after) != 0) badSticker++;
            /* 조각 표로 돌린 상태를 스티커 표로 거꾸로 돌리면 처음으로 와야 한다. */
            for (int i = 0; i < 24; i++) back[i] = after[dest[m][i]];
            if (memcmp(back, before, sizeof back) != 0) badInverse++;
        }
    }
    printf("번호 왕복 오류 %ld\n네 번 회전 오류 %ld\n역회전 오류 %ld\n스티커 대조 오류 %ld\n",
           badRank, badFour, badInverse, badSticker);
    return badRank || badFour || badInverse || badSticker;
}

int main(int argc, char **argv) {
    buildMoves();
    if (argc == 2 && strcmp(argv[1], "htm") == 0) return search(1);
    if (argc == 2 && strcmp(argv[1], "qtm") == 0) return search(0);
    if (argc == 2 && strcmp(argv[1], "check") == 0) return check();
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
