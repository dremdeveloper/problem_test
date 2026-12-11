/*
 * 문제 14: 2 × 2 큐브 너비 우선 탐색(대기열 사용)
 * 1) 같은 회전을 4번 하면 제자리인지, 3,674,160개 번호를 전부 되돌렸다 다시 매기면
 *    같은 번호인지, 회전 뒤에도 방향 합이 3의 배수인지 검증합니다.
 * 2) 90도만 한 번으로 세는 경우(QTM)와 180도도 한 번으로 세는 경우(HTM)를 탐색합니다.
 * 3) 대기열이 동시에 몇 칸까지 차는지 잽니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include "cube_common.h"

static unsigned char dist[CUBE_STATES];
static int queue[CUBE_STATES];

static void bfs(int half_turn_counts_one)
{
    memset(dist, 255, sizeof dist);
    Cube c;
    solved_cube(&c);
    int head = 0, tail = 0, peak = 0;
    dist[encode(&c)] = 0;
    queue[tail++] = encode(&c);
    while (head < tail) {
        int x = queue[head++];
        decode(x, &c);
        for (int face = 0; face < 3; face++) {
            Cube t = c;
            for (int times = 1; times <= 3; times++) {   /* 90, 180, 270도 */
                t = turn(&t, face);
                if (times == 2 && !half_turn_counts_one) continue;  /* QTM에서 180도는 두 번 */
                int y = encode(&t);
                if (dist[y] != 255) continue;
                dist[y] = dist[x] + 1;
                queue[tail++] = y;
            }
        }
        if (tail - head > peak) peak = tail - head;
    }
    int per[32] = { 0 }, max_d = 0;
    for (int i = 0; i < CUBE_STATES; i++)
        if (dist[i] != 255) { per[dist[i]]++; if (dist[i] > max_d) max_d = dist[i]; }
    printf("%s: 도달한 상태 %d개, 최장 거리 %d, 그 거리의 상태 %d개, 대기열 최대 %d칸\n",
           half_turn_counts_one ? "180도도 한 번(HTM)" : "90도만 한 번(QTM)",
           tail, max_d, per[max_d], peak);
    printf("  거리별:");
    for (int d = 0; d <= max_d; d++) printf(" %d", per[d]);
    printf("\n");
}

int main(void)
{
    Cube c, back;
    for (int face = 0; face < 3; face++) {
        solved_cube(&c);
        Cube t = c;
        for (int k = 0; k < 4; k++) t = turn(&t, face);
        printf("%c를 4번 돌리면 제자리: %s\n", FACE_NAME[face], same_cube(&t, &c) ? "예" : "아니오");
    }
    int bad_roundtrip = 0, bad_sum = 0;
    for (int x = 0; x < CUBE_STATES; x++) {
        decode(x, &c);
        if (encode(&c) != x) bad_roundtrip++;
        for (int face = 0; face < 3; face++) {
            Cube t = turn(&c, face);
            int s = 0;
            for (int i = 0; i < 8; i++) s += t.co[i];
            if (s % 3 != 0 || t.cp[FIXED_SLOT] != FIXED_SLOT) bad_sum++;
            decode(encode(&t), &back);
            if (!same_cube(&t, &back)) bad_roundtrip++;
        }
    }
    printf("번호 되돌리기 불일치 %d개, 회전 뒤 방향 합 또는 고정 조각 이상 %d개\n\n",
           bad_roundtrip, bad_sum);

    bfs(1);
    bfs(0);
    printf("\n메모리: 거리 배열 %zu바이트, 상태 수만큼 잡은 int 대기열 %zu바이트\n",
           sizeof dist, sizeof queue);
    return 0;
}
