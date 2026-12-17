/*
 * 2 × 2 큐브 공통 코드
 *
 * 2 × 2 큐브는 모서리 조각 8개로만 이루어집니다. 조각 자리를 0 ~ 7로 부르고,
 *   cp[i] = i번 자리에 있는 조각 번호
 *   co[i] = i번 자리 조각의 방향(0, 1, 2: 시계 방향으로 몇 번 비틀렸는지)
 * 로 상태를 나타냅니다.
 *
 * 큐브를 통째로 돌린 배치는 같은 배치로 보아야 하므로, 6번 자리 조각을 고정하고
 * 그 조각을 건드리지 않는 세 면(위 U, 오른쪽 R, 앞 F)만 돌립니다.
 * 그러면 나머지 7개 조각의 위치 7! = 5,040가지와 방향 3^6 = 729가지
 * (마지막 조각의 방향은 방향 합이 3의 배수가 되도록 정해짐)로
 * 3,674,160개 상태에 빈틈없이 번호를 붙일 수 있습니다.
 */
#ifndef CUBE_COMMON_H
#define CUBE_COMMON_H
#include <string.h>

#define CUBE_STATES 3674160      /* 5040 * 729 */
#define FIXED_SLOT 6

/* 시계 방향 90도 회전 하나: 새 i번 자리 = 옛 FROM[m][i]번 자리의 조각, 방향은 TWIST[m][i]만큼 더함 */
static const int FROM[3][8] = {
    { 3, 0, 1, 2, 4, 5, 6, 7 },      /* U: 0, 1, 2, 3번 자리가 돌아감, 방향 변화 없음 */
    { 4, 1, 2, 0, 7, 5, 6, 3 },      /* R: 0, 3, 7, 4번 자리 */
    { 1, 5, 2, 3, 0, 4, 6, 7 },      /* F: 0, 1, 5, 4번 자리 */
};
static const int TWIST[3][8] = {
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 2, 0, 0, 1, 1, 0, 0, 2 },
    { 1, 2, 0, 0, 2, 1, 0, 0 },
};
static const char FACE_NAME[3] = { 'U', 'R', 'F' };

/* 고정 조각(6번)을 뺀 7개 자리 */
static const int SLOTS7[7] = { 0, 1, 2, 3, 4, 5, 7 };
static const int FACT7[8] = { 1, 1, 2, 6, 24, 120, 720, 5040 };

typedef struct { int cp[8], co[8]; } Cube;

static void solved_cube(Cube *c)
{
    for (int i = 0; i < 8; i++) { c->cp[i] = i; c->co[i] = 0; }
}

__attribute__((unused)) static Cube turn(const Cube *c, int face)
{
    Cube n;
    for (int i = 0; i < 8; i++) {
        n.cp[i] = c->cp[FROM[face][i]];
        n.co[i] = (c->co[FROM[face][i]] + TWIST[face][i]) % 3;
    }
    return n;
}

/* 조각 번호 0~5, 7을 0~6으로 줄여 7개짜리 순열로 봅니다. */
static int piece_to_small(int piece) { return piece == 7 ? 6 : piece; }
static int small_to_piece(int small) { return small == 6 ? 7 : small; }

static int encode(const Cube *c)
{
    int p[7];
    for (int i = 0; i < 7; i++) p[i] = piece_to_small(c->cp[SLOTS7[i]]);
    int perm_rank = 0;
    for (int i = 0; i < 7; i++) {
        int smaller_after = 0;
        for (int j = i + 1; j < 7; j++) if (p[j] < p[i]) smaller_after++;
        perm_rank += smaller_after * FACT7[6 - i];
    }
    int ori_rank = 0;                       /* 앞의 6개 방향을 3진수로 */
    for (int i = 0; i < 6; i++) ori_rank = ori_rank * 3 + c->co[SLOTS7[i]];
    return perm_rank * 729 + ori_rank;
}

static void decode(int x, Cube *c)
{
    int perm_rank = x / 729, ori_rank = x % 729;
    int used[7] = { 0 };
    for (int i = 0; i < 7; i++) {
        int k = perm_rank / FACT7[6 - i];
        perm_rank %= FACT7[6 - i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (k == 0) { c->cp[SLOTS7[i]] = small_to_piece(v); used[v] = 1; break; }
            k--;
        }
    }
    c->cp[FIXED_SLOT] = FIXED_SLOT;
    c->co[FIXED_SLOT] = 0;
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        c->co[SLOTS7[i]] = ori_rank % 3;
        ori_rank /= 3;
        sum += c->co[SLOTS7[i]];
    }
    c->co[7] = (3 - sum % 3) % 3;           /* 방향 합이 3의 배수가 되도록 */
}

static int same_cube(const Cube *a, const Cube *b)
{
    return memcmp(a, b, sizeof(Cube)) == 0;
}
#endif
