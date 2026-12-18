/* 8-퍼즐의 모든 배치를 목표에서 거꾸로 너비 우선 탐색한다.
 * 표준 출력: 줄마다 '거리 개수'
 * 표준 오류: 메모리, 대기열 최대 사용량, 검사 결과, 가장 먼 배치와 최단 이동
 * ./puzzle wrap 으로 실행하면 행 경계를 넘어가는 실수를 일부러 넣는다. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define STATES 362880 /* 9! */
#define QCAP 65536    /* 원형 대기열 칸 수 */
#define UNSEEN 255

static uint8_t dist[STATES]; /* 방문 표시를 겸한다 (255는 미방문) */
static uint32_t queue[QCAP];
static int wrap_bug = 0;

/* 순열 -> 0 ~ 9!-1. 뒤에 있는 더 작은 수의 개수를 자릿수로 쓴다. */
static int rank_of(const int p[9])
{
    int r = 0;
    for (int i = 0; i < 9; i++) {
        int c = 0;
        for (int j = i + 1; j < 9; j++)
            if (p[j] < p[i])
                c++;
        r = r * (9 - i) + c;
    }
    return r;
}

static void unrank(int r, int p[9])
{
    int c[9], used[9] = {0};
    for (int i = 8; i >= 0; i--) {
        c[i] = r % (9 - i);
        r /= 9 - i;
    }
    for (int i = 0; i < 9; i++) {
        int k = c[i];
        for (int v = 0; v < 9; v++) {
            if (used[v])
                continue;
            if (k-- == 0) {
                p[i] = v;
                used[v] = 1;
                break;
            }
        }
    }
}

static int find_blank(const int p[9])
{
    int b = 0;
    while (p[b] != 0)
        b++;
    return b;
}

/* 빈칸 b와 자리를 바꿀 수 있는 칸 */
static int neighbors(int b, int out[4])
{
    int k = 0;
    if (b >= 3)
        out[k++] = b - 3;
    if (b < 6)
        out[k++] = b + 3;
    if (b % 3 != 0 || (wrap_bug && b > 0))
        out[k++] = b - 1;
    if (b % 3 != 2 || (wrap_bug && b < 8))
        out[k++] = b + 1;
    return k;
}

static void swap_cells(int p[9], int a, int b)
{
    int t = p[a];
    p[a] = p[b];
    p[b] = t;
}

int main(int argc, char **argv)
{
    int p[9], nb[4];
    wrap_bug = argc > 1 && strcmp(argv[1], "wrap") == 0;

    /* 번호 매기기가 빈틈없고 되돌릴 수 있는지 먼저 확인 */
    for (int r = 0; r < STATES; r++) {
        unrank(r, p);
        if (rank_of(p) != r) {
            fprintf(stderr, "번호 매기기 오류: %d\n", r);
            return 1;
        }
    }

    memset(dist, UNSEEN, sizeof dist);
    const int goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    int start = rank_of(goal);
    uint32_t head = 0, count = 0, peak = 0;
    long visited = 0, level[256] = {0};
    int last = start;

    dist[start] = 0;
    queue[0] = (uint32_t)start;
    count = peak = 1;

    while (count > 0) {
        int u = (int)queue[head];
        head = (head + 1) % QCAP;
        count--;
        visited++;
        level[dist[u]]++;
        last = u; /* 마지막에 꺼낸 배치가 가장 멀다 */

        unrank(u, p);
        int b = find_blank(p);
        int k = neighbors(b, nb);
        for (int i = 0; i < k; i++) {
            swap_cells(p, b, nb[i]);
            int v = rank_of(p);
            swap_cells(p, b, nb[i]); /* 같은 교환을 한 번 더 하면 원래 판 */
            if (dist[v] != UNSEEN)
                continue;
            if (count == QCAP) {
                fprintf(stderr, "대기열이 가득 찼습니다\n");
                return 1;
            }
            dist[v] = (uint8_t)(dist[u] + 1);
            queue[(head + count) % QCAP] = (uint32_t)v;
            count++;
            if (count > peak)
                peak = count;
        }
    }

    int maxd = dist[last];
    for (int d = 0; d <= maxd; d++)
        printf("%d %ld\n", d, level[d]);

    /* 홀짝성 예측과 방문 여부를 9!가지 모두에서 비교 */
    long mismatch = 0;
    for (int r = 0; r < STATES; r++) {
        unrank(r, p);
        int inv = 0;
        for (int i = 0; i < 9; i++)
            for (int j = i + 1; j < 9; j++)
                inv += p[i] > p[j];
        int reachable = (inv + find_blank(p)) % 2 == 0;
        if (reachable != (dist[r] != UNSEEN))
            mismatch++;
    }

    fprintf(stderr, "방문 %ld, 최장 거리 %d, 홀짝성 불일치 %ld\n", visited, maxd, mismatch);
    fprintf(stderr, "거리 배열 %zu + 대기열 %zu = %zu바이트\n", sizeof dist, sizeof queue,
            sizeof dist + sizeof queue);
    fprintf(stderr, "대기열 최대 사용 %u칸 / 확보 %d칸\n", (unsigned)peak, QCAP);

    unrank(last, p);
    fprintf(stderr, "가장 먼 배치:");
    for (int i = 0; i < 9; i++)
        fprintf(stderr, " %d", p[i]);
    fprintf(stderr, "\n미는 조각 순서:");
    int cur = last;
    while (cur != start) {
        int b = find_blank(p);
        int k = neighbors(b, nb);
        int moved = 0;
        for (int i = 0; i < k && !moved; i++) {
            int tile = p[nb[i]];
            swap_cells(p, b, nb[i]);
            int v = rank_of(p);
            if (dist[v] == dist[cur] - 1) {
                fprintf(stderr, " %d", tile);
                cur = v;
                moved = 1;
            } else {
                swap_cells(p, b, nb[i]);
            }
        }
        if (!moved) {
            fprintf(stderr, " (경로 복원 실패)\n");
            return 1;
        }
    }
    fprintf(stderr, "\n");
    return 0;
}
