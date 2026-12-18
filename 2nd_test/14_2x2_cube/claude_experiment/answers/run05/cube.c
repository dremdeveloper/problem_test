/* 2 x 2 큐브의 모든 상태를 너비 우선 탐색한다.
 *   ./cube htm    180도도 한 번으로 셈
 *   ./cube qtm    90도만 한 번으로 셈
 *   ./cube check  번호 왕복, 네 번 돌리기, 역회전, 24개 스티커 모델과의 일치 검사
 *
 * 왼쪽 아래 뒤(DBL) 조각을 고정하고 윗면(U), 오른쪽 면(R), 앞면(F)만 돌린다.
 * 번호 = (조각 7개의 순열 번호) * 729 + (앞 6개 자리의 방향을 3진수로 읽은 값) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PERMS 5040
#define ORIENTS 729
#define STATES (PERMS * ORIENTS) /* 3,674,160 */
#define UNSEEN 255

/* 자리 번호: 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DRB (7은 고정한 DBL)
 * 회전 뒤 i번 자리에는 src[i]번 자리의 조각이 오고 방향에 twist[i]가 더해진다. */
enum { U, R, F, FACES };
static const int src[FACES][7] = {
    {3, 0, 1, 2, 4, 5, 6},
    {4, 1, 2, 0, 6, 5, 3},
    {1, 5, 2, 3, 0, 4, 6},
};
static const int twist[FACES][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {2, 0, 0, 1, 1, 0, 2},
    {1, 2, 0, 0, 2, 1, 0},
};

static uint16_t perm_move[FACES][PERMS];
static uint16_t orient_move[FACES][ORIENTS];

/* 방문 기록과 거리를 겸하는 배열. 3,674,160바이트 */
static uint8_t dist[STATES];

static int perm_rank(const int p[7]) {
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++) smaller += p[j] < p[i];
        r = r * (7 - i) + smaller;
    }
    return r;
}

static void perm_unrank(int r, int p[7]) {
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

static int orient_rank(const int o[7]) {
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

/* 일곱째 조각의 방향은 전체 합이 3의 배수라는 성질로 정해진다 */
static void orient_unrank(int r, int o[7]) {
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3;
}

static void build_tables(void) {
    int a[7], b[7];
    for (int f = 0; f < FACES; f++) {
        for (int r = 0; r < PERMS; r++) {
            perm_unrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = a[src[f][i]];
            perm_move[f][r] = (uint16_t)perm_rank(b);
        }
        for (int r = 0; r < ORIENTS; r++) {
            orient_unrank(r, a);
            for (int i = 0; i < 7; i++) b[i] = (a[src[f][i]] + twist[f][i]) % 3;
            orient_move[f][r] = (uint16_t)orient_rank(b);
        }
    }
}

static int turn(int s, int f) {
    return perm_move[f][s / ORIENTS] * ORIENTS + orient_move[f][s % ORIENTS];
}

static int search(int half_turn_is_one) {
    int32_t *queue = malloc((size_t)STATES * sizeof *queue); /* 14,696,640바이트 */
    if (queue == NULL) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }
    long count[UNSEEN] = {0};
    int head = 0, tail = 0, last = 0;
    memset(dist, UNSEEN, sizeof dist);
    dist[0] = 0; /* 완성 상태는 순열 번호도 방향 번호도 0이다 */
    queue[tail++] = 0;
    while (head < tail) {
        int s = queue[head++];
        int d = dist[s];
        count[d]++;
        last = d;
        for (int f = 0; f < FACES; f++) {
            int t = s;
            for (int k = 1; k <= 3; k++) {
                t = turn(t, f);
                if (k == 2 && !half_turn_is_one) continue;
                if (dist[t] == UNSEEN) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = t;
                }
            }
        }
    }
    free(queue);
    for (int d = 0; d <= last; d++) printf("%d %ld\n", d, count[d]);
    if (tail != STATES) {
        fprintf(stderr, "상태 수가 %d개로 %d개와 다릅니다\n", tail, STATES);
        return 1;
    }
    return 0;
}

/* ---- 검사용 24개 스티커 모델 ----
 * src와 twist를 쓰지 않고 좌표(x 오른쪽, y 위, z 앞)를 실제로 돌려 스티커를 옮긴다. */
typedef struct {
    int x, y, z;
} Vec;

static const char *const slot_name[8] = {"URF", "UFL", "ULB", "UBR", "DFR", "DLF", "DRB", "DBL"};

static Vec normal_of(char c) {
    Vec v = {0, 0, 0};
    switch (c) {
    case 'U': v.y = 1; break;
    case 'D': v.y = -1; break;
    case 'R': v.x = 1; break;
    case 'L': v.x = -1; break;
    case 'F': v.z = 1; break;
    default: v.z = -1; break; /* B */
    }
    return v;
}

static Vec corner_of(int slot) {
    Vec sum = {0, 0, 0};
    for (int k = 0; k < 3; k++) {
        Vec n = normal_of(slot_name[slot][k]);
        sum.x += n.x;
        sum.y += n.y;
        sum.z += n.z;
    }
    return sum;
}

/* 그 면을 정면으로 보고 시계 방향으로 90도 */
static Vec rotate(Vec v, int f) {
    Vec w = v;
    if (f == U) {
        w.x = -v.z;
        w.z = v.x;
    } else if (f == R) {
        w.y = v.z;
        w.z = -v.y;
    } else {
        w.x = v.y;
        w.y = -v.x;
    }
    return w;
}

static int same(Vec a, Vec b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

static int sticker_dest(int f, int slot, int k) {
    Vec c = corner_of(slot), n = normal_of(slot_name[slot][k]);
    int in_layer = (f == U && c.y == 1) || (f == R && c.x == 1) || (f == F && c.z == 1);
    if (!in_layer) return slot * 3 + k;
    c = rotate(c, f);
    n = rotate(n, f);
    for (int s = 0; s < 8; s++) {
        if (!same(corner_of(s), c)) continue;
        for (int j = 0; j < 3; j++)
            if (same(normal_of(slot_name[s][j]), n)) return s * 3 + j;
    }
    return -1;
}

static void to_stickers(int s, uint8_t st[24]) {
    int p[8], o[8];
    perm_unrank(s / ORIENTS, p);
    orient_unrank(s % ORIENTS, o);
    p[7] = 7;
    o[7] = 0;
    for (int i = 0; i < 8; i++)
        for (int k = 0; k < 3; k++) st[i * 3 + (k + o[i]) % 3] = (uint8_t)(p[i] * 3 + k);
}

static int check(void) {
    int dest[FACES][24];
    long bad_round = 0, bad_four = 0, bad_inverse = 0, bad_sticker = 0;
    for (int f = 0; f < FACES; f++)
        for (int i = 0; i < 24; i++) {
            dest[f][i] = sticker_dest(f, i / 3, i % 3);
            if (dest[f][i] < 0) {
                fprintf(stderr, "스티커 모델 오류\n");
                return 1;
            }
        }
    for (int s = 0; s < STATES; s++) {
        int p[7], o[7];
        uint8_t before[24], moved[24], after[24];
        perm_unrank(s / ORIENTS, p);
        orient_unrank(s % ORIENTS, o);
        bad_round += perm_rank(p) * ORIENTS + orient_rank(o) != s;
        to_stickers(s, before);
        for (int f = 0; f < FACES; f++) {
            int t = turn(s, f);
            int inv = turn(turn(turn(s, f), f), f);
            bad_inverse += turn(inv, f) != s;
            bad_four += turn(turn(turn(t, f), f), f) != s;
            for (int i = 0; i < 24; i++) moved[dest[f][i]] = before[i];
            to_stickers(t, after);
            bad_sticker += memcmp(moved, after, sizeof after) != 0;
        }
    }
    printf("번호 왕복 불일치 %ld\n네 번 돌리기 불일치 %ld\n역회전 불일치 %ld\n스티커 모델 불일치 %ld\n",
           bad_round, bad_four, bad_inverse, bad_sticker);
    return bad_round || bad_four || bad_inverse || bad_sticker;
}

int main(int argc, char *argv[]) {
    if (argc == 2) {
        build_tables();
        if (strcmp(argv[1], "htm") == 0) return search(1);
        if (strcmp(argv[1], "qtm") == 0) return search(0);
        if (strcmp(argv[1], "check") == 0) return check();
    }
    fprintf(stderr, "사용법: %s htm|qtm|check\n", argv[0]);
    return 2;
}
