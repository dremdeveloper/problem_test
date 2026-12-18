/* 8-퍼즐의 모든 배치를 목표에서 거꾸로 너비 우선 탐색한다.
 *   ./puzzle          거리마다 배치 수를 출력
 *   ./puzzle far      가장 먼 배치 하나와 목표까지의 최단 이동을 출력
 *   ./puzzle verify   번호 매기기, 이동 되돌리기, 홀짝성을 검사
 *   ./puzzle wrap     행 경계를 넘어가는 실수를 일부러 넣고 거리표를 출력
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STATES 362880u /* 9! */
#define QCAP 65536u    /* 원형 큐의 칸 수 */
#define UNSEEN 255u    /* 최장 거리보다 큰 값을 미방문 표시로 쓴다 */

static uint8_t dist[STATES];  /* 방문 표시와 거리를 겸한다: 362,880바이트 */
static uint32_t queue[QCAP];  /* 262,144바이트 */

static const uint32_t FACT[9] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

static uint32_t rank_board(const int b[9])
{
    uint32_t r = 0;
    int i, j;

    for (i = 0; i < 9; i++) {
        uint32_t smaller = 0;

        for (j = i + 1; j < 9; j++)
            if (b[j] < b[i])
                smaller++;
        r += smaller * FACT[i];
    }
    return r;
}

static void unrank_board(uint32_t r, int b[9])
{
    int left[9], i, j;

    for (i = 0; i < 9; i++)
        left[i] = i;
    for (i = 0; i < 9; i++) {
        int pick = (int)(r / FACT[i]);

        r %= FACT[i];
        b[i] = left[pick];
        for (j = pick; j < 8 - i; j++)
            left[j] = left[j + 1];
    }
}

static int find_blank(const int b[9])
{
    int p = 0;

    while (b[p] != 0)
        p++;
    return p;
}

/* 빈칸이 p에 있을 때 옮겨 갈 수 있는 칸. wrap이면 일부러 행 경계를 무시한다. */
static int neighbors(int p, int wrap, int out[4])
{
    int c = p % 3, k = 0;

    if (p >= 3)
        out[k++] = p - 3;
    if (p < 6)
        out[k++] = p + 3;
    if (wrap ? p > 0 : c > 0)
        out[k++] = p - 1;
    if (wrap ? p < 8 : c < 2)
        out[k++] = p + 1;
    return k;
}

static void swap_cells(int b[9], int p, int q)
{
    int t = b[p];

    b[p] = b[q];
    b[q] = t;
}

/* 큐에 한꺼번에 들어 있던 배치 수의 최댓값을 돌려준다. */
static uint32_t bfs(int wrap)
{
    static const int goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t head = 0, tail = 0, used = 0, peak = 0, start = rank_board(goal);

    memset(dist, (int)UNSEEN, sizeof dist);
    dist[start] = 0;
    queue[tail] = start;
    tail = (tail + 1) % QCAP;
    used = peak = 1;

    while (used > 0) {
        uint32_t cur = queue[head];
        int b[9], to[4], p, k, i;

        head = (head + 1) % QCAP;
        used--;
        unrank_board(cur, b);
        p = find_blank(b);
        k = neighbors(p, wrap, to);
        for (i = 0; i < k; i++) {
            uint32_t next;

            swap_cells(b, p, to[i]);
            next = rank_board(b);
            swap_cells(b, p, to[i]);
            if (dist[next] != UNSEEN)
                continue;
            if (used == QCAP) {
                fprintf(stderr, "큐가 가득 찼습니다.\n");
                exit(1);
            }
            dist[next] = (uint8_t)(dist[cur] + 1);
            queue[tail] = next;
            tail = (tail + 1) % QCAP;
            used++;
            if (used > peak)
                peak = used;
        }
    }
    return peak;
}

static void print_table(uint32_t peak)
{
    uint32_t count[256] = {0}, visited = 0, s;
    int d;

    for (s = 0; s < STATES; s++)
        count[dist[s]]++;
    for (d = 0; d < (int)UNSEEN && count[d] > 0; d++) {
        printf("%d %u\n", d, (unsigned)count[d]);
        visited += count[d];
    }
    fprintf(stderr, "방문 %u, 큐 최대 사용 %u칸, 큐 용량 %u칸, 메모리 %zu바이트\n",
            (unsigned)visited, (unsigned)peak, (unsigned)QCAP,
            sizeof dist + sizeof queue);
}

static void print_board(const int b[9])
{
    printf("%d %d %d / %d %d %d / %d %d %d\n",
           b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
}

static void print_farthest(void)
{
    uint32_t s, far = 0;
    int b[9], best = -1, d;

    for (s = 0; s < STATES; s++)
        if (dist[s] != UNSEEN && (int)dist[s] > best) {
            best = dist[s];
            far = s;
        }
    unrank_board(far, b);
    printf("거리 %d\n", best);
    print_board(b);
    for (d = best; d > 0; d--) {
        int to[4], p = find_blank(b), k = neighbors(p, 0, to), i;

        for (i = 0; i < k; i++) {
            int tile = b[to[i]];

            swap_cells(b, p, to[i]);
            if (dist[rank_board(b)] == d - 1) {
                printf("%d번 조각 이동: ", tile);
                print_board(b);
                break;
            }
            swap_cells(b, p, to[i]);
        }
    }
}

static int verify(void)
{
    uint32_t s;
    int p, q, bad = 0;

    /* 이동은 맞닿은 칸끼리만, 그리고 양방향으로 있어야 한다. */
    for (p = 0; p < 9; p++)
        for (q = 0; q < 9; q++) {
            int to[4], k = neighbors(p, 0, to), i, has = 0;
            int touch = abs(p / 3 - q / 3) + abs(p % 3 - q % 3) == 1;

            for (i = 0; i < k; i++)
                if (to[i] == q)
                    has = 1;
            if (has != touch)
                bad++;
        }

    for (s = 0; s < STATES; s++) {
        int b[9], i, j, inv = 0, seen = 0, even;

        unrank_board(s, b);
        for (i = 0; i < 9; i++)
            seen |= 1 << b[i];
        if (seen != 0x1FF || rank_board(b) != s)
            bad++;
        for (i = 0; i < 9; i++)
            for (j = i + 1; j < 9; j++)
                if (b[i] > b[j])
                    inv++;
        p = find_blank(b);
        even = (inv + (2 - p / 3) + (2 - p % 3)) % 2 == 0;
        if (even != (dist[s] != UNSEEN))
            bad++;
    }
    printf("%s (어긋난 곳 %d)\n", bad ? "실패" : "통과", bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";
    uint32_t peak = bfs(strcmp(mode, "wrap") == 0);

    if (strcmp(mode, "far") == 0)
        print_farthest();
    else if (strcmp(mode, "verify") == 0)
        return verify();
    else
        print_table(peak);
    return 0;
}
