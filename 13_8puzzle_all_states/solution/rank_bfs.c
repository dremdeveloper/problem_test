/*
 * 문제 13: 순열 번호 + 1바이트 배열 + 대기열로 너비 우선 탐색
 * - 9!개 순열 전부 번호를 매겼다 되돌려 원래 순열이 나오는지 검증
 * - 완성 배치에서 거꾸로 탐색해 거리마다 배치 수, 가장 먼 배치 출력
 * - 도달한 배치와 역순 쌍 홀짝이 짝수인 배치가 정확히 같은지 확인
 * - 대기열이 실제로 동시에 몇 칸까지 차는지 측정
 */
#include <stdio.h>
#include <stdlib.h>
#include "puzzle_common.h"

static unsigned char dist[STATES];   /* 255 = 아직 방문 안 함 */
static int queue[STATES];            /* 흔히 쓰는 "최대 크기 배열" 대기열 */

int main(void)
{
    int p[9], q[9];

    for (int r = 0; r < STATES; r++) {
        unrank(r, p);
        if (rank_of(p) != r) { printf("번호 되돌리기 실패: %d\n", r); return 1; }
    }
    printf("9!개 순열 번호 매기기/되돌리기: 모두 원래대로\n");

    memset(dist, 255, sizeof dist);
    int goal[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    int start = rank_of(goal);
    int head = 0, tail = 0, peak = 0;
    dist[start] = 0;
    queue[tail++] = start;
    while (head < tail) {
        int r = queue[head++];
        unrank(r, p);
        int next[4], n = neighbors(p, next);
        for (int k = 0; k < n; k++) {
            if (dist[next[k]] != 255) continue;
            dist[next[k]] = dist[r] + 1;
            queue[tail++] = next[k];
        }
        if (tail - head > peak) peak = tail - head;
    }

    int max_d = 0, per[64] = { 0 };
    for (int r = 0; r < STATES; r++)
        if (dist[r] != 255) { per[dist[r]]++; if (dist[r] > max_d) max_d = dist[r]; }
    printf("도달한 배치: %d개, 가장 먼 거리: %d\n\n거리별 배치 수\n", tail, max_d);
    for (int d = 0; d <= max_d; d++) printf("  %2d: %6d\n", d, per[d]);

    printf("\n%d번 움직여야 하는 배치\n", max_d);
    for (int r = 0; r < STATES; r++)
        if (dist[r] == max_d) { unrank(r, q); print_board(q); printf("\n"); }

    int mismatch = 0;
    for (int r = 0; r < STATES; r++) {
        unrank(r, p);
        int reachable = dist[r] != 255;
        if (reachable != (inversion_parity(p) == 0)) mismatch++;
    }
    printf("도달 여부와 '역순 쌍 개수가 짝수'가 다른 배치: %d개\n\n", mismatch);

    printf("메모리\n");
    printf("  거리 배열(1바이트 x 9!):        %8zu바이트\n", sizeof dist);
    printf("  대기열(int x 9!, 최대 크기):    %8zu바이트\n", sizeof queue);
    printf("  둘을 합친 값:                   %8zu바이트\n", sizeof dist + sizeof queue);
    printf("  대기열에 동시에 들어 있던 최대: %8d칸 (int로 %d바이트)\n", peak, peak * 4);
    return 0;
}
