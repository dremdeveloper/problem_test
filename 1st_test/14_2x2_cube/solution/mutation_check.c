/*
 * 문제 14: 문제가 권하는 검증이 회전 정의의 실수를 실제로 잡아내는지 확인
 *
 * 손으로 회전을 정의할 때 흔히 할 만한 실수를 일부러 넣고, 세 가지 검증
 *   (가) 같은 회전 4번이면 제자리
 *   (나) 번호 매기기와 되돌리기가 서로 맞는지(회전한 상태까지 포함)
 *   (다) 탐색한 전체 상태 수가 3,674,160인지
 * 가 각각 실수를 잡는지 봅니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include "cube_common.h"

static int from_m[3][8], twist_m[3][8];
static unsigned char dist[CUBE_STATES];
static int queue[CUBE_STATES];

static Cube turn_m(const Cube *c, int face)
{
    Cube n;
    for (int i = 0; i < 8; i++) {
        n.cp[i] = c->cp[from_m[face][i]];
        n.co[i] = (c->co[from_m[face][i]] + twist_m[face][i]) % 3;
    }
    return n;
}

static void check(const char *name)
{
    int four_ok = 1;
    for (int face = 0; face < 3; face++) {
        Cube c, t;
        solved_cube(&c);
        t = c;
        for (int k = 0; k < 4; k++) t = turn_m(&t, face);
        if (!same_cube(&t, &c)) four_ok = 0;
    }
    int roundtrip_bad = 0;
    for (int x = 0; x < CUBE_STATES; x += 7) {
        Cube c, t, back;
        decode(x, &c);
        for (int face = 0; face < 3; face++) {
            t = turn_m(&c, face);
            decode(encode(&t), &back);
            if (!same_cube(&t, &back)) roundtrip_bad++;
        }
    }
    memset(dist, 255, sizeof dist);
    Cube c;
    solved_cube(&c);
    int head = 0, tail = 0;
    dist[encode(&c)] = 0;
    queue[tail++] = encode(&c);
    while (head < tail) {
        int x = queue[head++];
        decode(x, &c);
        for (int face = 0; face < 3; face++) {
            Cube t = c;
            for (int k = 1; k <= 3; k++) {
                t = turn_m(&t, face);
                int y = encode(&t);
                if (dist[y] == 255) { dist[y] = dist[x] + 1; queue[tail++] = y; }
            }
        }
    }
    int max_d = 0, per[32] = { 0 };
    for (int i = 0; i < CUBE_STATES; i++)
        if (dist[i] != 255) { per[dist[i]]++; if (dist[i] > max_d) max_d = dist[i]; }
    printf("%-34s (가) %s  (나) 불일치 %6d  (다) 상태 %7d개 %s, 180도 기준 최장 %d\n", name,
           four_ok ? "통과" : "실패", roundtrip_bad, tail, tail == CUBE_STATES ? "통과" : "실패", max_d);
    printf("    거리별:");
    for (int d = 0; d <= max_d; d++) printf(" %d", per[d]);
    printf("\n");
}

static void reset(void)
{
    memcpy(from_m, FROM, sizeof from_m);
    memcpy(twist_m, TWIST, sizeof twist_m);
}

int main(void)
{
    reset();
    check("올바른 정의");

    reset();
    twist_m[1][0] = 1; twist_m[1][3] = 2; twist_m[1][4] = 2; twist_m[1][7] = 1;
    check("R의 방향 1과 2를 뒤바꿈");

    reset();
    twist_m[1][0] = 1; twist_m[1][3] = 1; twist_m[1][4] = 1; twist_m[1][7] = 1;
    check("R의 방향을 모두 1로");

    reset();
    twist_m[2][0] = 0; twist_m[2][1] = 0; twist_m[2][4] = 0; twist_m[2][5] = 0;
    check("F의 방향 변화를 빠뜨림");

    reset();
    from_m[2][0] = 4; from_m[2][4] = 0;
    check("F에서 두 자리를 맞바꾸기만 함");

    reset();
    twist_m[0][0] = 1; twist_m[0][2] = 2;
    check("U에 방향 변화를 잘못 넣음");
    return 0;
}
