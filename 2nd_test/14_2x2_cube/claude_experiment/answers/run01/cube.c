/* 프로젝트 14 2 x 2 큐브의 최장 거리
 * 사용법: ./cube htm | ./cube qtm | ./cube check
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 윗면(U), 오른쪽 면(R), 앞면(F)만 돌린다.
 * 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB
 * 상태 번호 = 순열 번호(0~5039) * 729 + 방향 번호(0~728) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PERMS 5040
#define TWISTS 729
#define STATES (PERMS * TWISTS) /* 3,674,160 */
#define UNSEEN 255

/* 시계 방향 90도. 자리 i에는 FROM[m][i] 자리의 조각이 오고 방향이 TURN[m][i]만큼 는다 */
static const int FROM[3][7] = {
    {3, 0, 1, 2, 4, 5, 6}, /* U */
    {4, 1, 2, 0, 6, 5, 3}, /* R */
    {1, 5, 2, 3, 0, 4, 6}  /* F */
};
static const int TURN[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0}
};

static uint8_t dist[STATES]; /* 방문 기록을 겸한다. 3,674,160바이트 */
static uint16_t permMove[3][PERMS];
static uint16_t twistMove[3][TWISTS];

static int encodePerm(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++) smaller += p[j] < p[i];
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void decodePerm(int r, int p[7]) {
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
        p[i] = v;
    }
}

static int encodeTwist(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void decodeTwist(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        sum += o[i];
        r /= 3;
    }
    o[6] = (3 - sum % 3) % 3; /* 방향의 합은 늘 3의 배수 */
}

static void buildTables(void) {
    int a[7], b[7];
    for (int m = 0; m < 3; m++) {
        for (int r = 0; r < PERMS; r++) {
            decodePerm(r, a);
            for (int i = 0; i < 7; i++) b[i] = a[FROM[m][i]];
            permMove[m][r] = (uint16_t)encodePerm(b);
        }
        for (int r = 0; r < TWISTS; r++) {
            decodeTwist(r, a);
            for (int i = 0; i < 7; i++) b[i] = (a[FROM[m][i]] + TURN[m][i]) % 3;
            twistMove[m][r] = (uint16_t)encodeTwist(b);
        }
    }
}

static int search(int countHalfTurn) {
    uint32_t *queue = malloc((size_t)STATES * sizeof *queue);
    if (queue == NULL) {
        fprintf(stderr, "메모리가 부족합니다.\n");
        return 1;
    }
    unsigned long count[UNSEEN] = {0};
    memset(dist, UNSEEN, sizeof dist);
    int head = 0, tail = 0, last = 0;
    dist[0] = 0; /* 완성 상태의 번호는 0 */
    queue[tail++] = 0;
    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        count[d]++;
        last = d;
        for (int m = 0; m < 3; m++) {
            int p = (int)(s / TWISTS), t = (int)(s % TWISTS);
            for (int k = 1; k <= 3; k++) { /* 90도, 180도, 270도(= -90도) */
                p = permMove[m][p];
                t = twistMove[m][t];
                if (k == 2 && !countHalfTurn) continue;
                uint32_t next = (uint32_t)(p * TWISTS + t);
                if (dist[next] == UNSEEN) {
                    dist[next] = (uint8_t)(d + 1);
                    queue[tail++] = next;
                }
            }
        }
    }
    free(queue);
    for (int d = 0; d <= last; d++) printf("%d %lu\n", d, count[d]);
    if (tail != STATES) {
        fprintf(stderr, "상태 수가 %d개입니다. %d개여야 합니다.\n", tail, STATES);
        return 1;
    }
    return 0;
}

/* ---- 여기부터 검사용. 위의 FROM, TURN을 쓰지 않고 좌표를 돌려 스티커를 옮긴다 ---- */

enum { U, R, F, D, L, B };
/* x는 오른쪽, y는 위, z는 앞 */
static const int NORMAL[6][3] = {
    {0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}
};
/* 자리마다 스티커가 붙은 면. U나 D에서 시작해 시계 방향으로 적는다 */
static const int FACE[7][3] = {
    {U, R, F}, {U, F, L}, {U, L, B}, {U, B, R}, {D, F, R}, {D, L, F}, {D, R, B}
};

static void rotate(int m, const int v[3], int w[3]) {
    if (m == U) { w[0] = -v[2]; w[1] = v[1]; w[2] = v[0]; }       /* F -> L */
    else if (m == R) { w[0] = v[0]; w[1] = v[2]; w[2] = -v[1]; }  /* F -> U */
    else { w[0] = v[1]; w[1] = -v[0]; w[2] = v[2]; }              /* U -> R */
}

static void corner(int i, int c[3]) {
    for (int a = 0; a < 3; a++)
        c[a] = NORMAL[FACE[i][0]][a] + NORMAL[FACE[i][1]][a] + NORMAL[FACE[i][2]][a];
}

/* 면 m을 돌렸을 때 스티커 자리 k가 옮겨 가는 자리 */
static int stickerTarget(int m, int k) {
    int i = k / 3, c[3], c2[3], n2[3];
    if (FACE[i][0] != m && FACE[i][1] != m && FACE[i][2] != m) return k;
    corner(i, c);
    rotate(m, c, c2);
    rotate(m, NORMAL[FACE[i][k % 3]], n2);
    for (int j = 0; j < 7; j++) {
        corner(j, c);
        if (memcmp(c, c2, sizeof c) != 0) continue;
        for (int s = 0; s < 3; s++)
            if (memcmp(NORMAL[FACE[j][s]], n2, sizeof n2) == 0) return j * 3 + s;
    }
    return -1;
}

static void toStickers(int state, uint8_t S[21]) {
    int p[7], o[7];
    decodePerm(state / TWISTS, p);
    decodeTwist(state % TWISTS, o);
    for (int i = 0; i < 7; i++)
        for (int n = 0; n < 3; n++)
            S[i * 3 + (n + o[i]) % 3] = (uint8_t)(p[i] * 3 + n);
}

static int step(int m, int s) {
    return permMove[m][s / TWISTS] * TWISTS + twistMove[m][s % TWISTS];
}

static int check(void) {
    int target[3][21];
    for (int m = 0; m < 3; m++)
        for (int k = 0; k < 21; k++) {
            target[m][k] = stickerTarget(m, k);
            if (target[m][k] < 0) {
                printf("스티커 자리를 찾지 못했습니다: 회전 %d, 자리 %d\n", m, k);
                return 1;
            }
        }
    for (int s = 0; s < STATES; s++) {
        int p[7], o[7];
        uint8_t S[21], moved[21], T[21];
        decodePerm(s / TWISTS, p);
        decodeTwist(s % TWISTS, o);
        if (encodePerm(p) * TWISTS + encodeTwist(o) != s) {
            printf("번호 왕복 실패: 상태 %d\n", s);
            return 1;
        }
        toStickers(s, S);
        for (int m = 0; m < 3; m++) {
            int next = step(m, s);
            for (int k = 0; k < 21; k++) moved[target[m][k]] = S[k];
            toStickers(next, T);
            if (memcmp(moved, T, sizeof T) != 0) {
                printf("스티커와 불일치: 상태 %d, 회전 %d\n", s, m);
                return 1;
            }
            /* 역회전은 같은 회전 세 번 */
            if (step(m, step(m, step(m, next))) != s) {
                printf("역회전 실패: 상태 %d, 회전 %d\n", s, m);
                return 1;
            }
        }
    }
    printf("모든 상태와 회전에서 일치합니다.\n");
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc == 2) {
        buildTables();
        if (strcmp(argv[1], "htm") == 0) return search(1);
        if (strcmp(argv[1], "qtm") == 0) return search(0);
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
