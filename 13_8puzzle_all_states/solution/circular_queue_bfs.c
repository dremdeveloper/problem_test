/*
 * 문제 13: 대기열까지 합쳐 1MB 이하로 탐색하기
 * 대기열을 9!칸짜리 배열로 잡으면 그것만 1,451,520바이트입니다.
 * 너비 우선 탐색에서 대기열에는 많아야 "지금 단계와 다음 단계"의 배치만 들어 있으므로,
 * 가장 붐빌 때보다 조금 큰 원형 대기열(끝에 닿으면 처음으로 돌아가는 배열)이면 됩니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include "puzzle_common.h"

#define QUEUE_CAP 32768             /* 2의 거듭제곱: 위치를 & (QUEUE_CAP - 1)로 돌림 */

static unsigned char dist[STATES];
static int queue[QUEUE_CAP];

int main(void)
{
    int p[9];
    memset(dist, 255, sizeof dist);
    int goal[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    int start = rank_of(goal);
    long long head = 0, tail = 0;
    int visited = 1, max_d = 0, overflow = 0;
    dist[start] = 0;
    queue[tail++ & (QUEUE_CAP - 1)] = start;
    while (head < tail) {
        int r = queue[head++ & (QUEUE_CAP - 1)];
        unrank(r, p);
        int next[4], n = neighbors(p, next);
        for (int k = 0; k < n; k++) {
            if (dist[next[k]] != 255) continue;
            if (tail - head >= QUEUE_CAP) { overflow = 1; break; }
            dist[next[k]] = dist[r] + 1;
            if (dist[next[k]] > max_d) max_d = dist[next[k]];
            queue[tail++ & (QUEUE_CAP - 1)] = next[k];
            visited++;
        }
    }
    int at_max = 0;
    for (int r = 0; r < STATES; r++) if (dist[r] == max_d) at_max++;
    printf("넘침: %s, 도달한 배치 %d개, 가장 먼 거리 %d, 그 거리의 배치 %d개\n",
           overflow ? "있음" : "없음", visited, max_d, at_max);
    printf("메모리: 거리 배열 %zu + 대기열 %zu = %zu바이트\n",
           sizeof dist, sizeof queue, sizeof dist + sizeof queue);
    return 0;
}
