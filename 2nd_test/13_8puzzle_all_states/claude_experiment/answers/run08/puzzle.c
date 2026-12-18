#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* 8-퍼즐: 목표 배치에서 너비 우선 탐색 한 번.
 * 표준 출력: '거리 개수'만. 메모리, 검사 결과, 가장 먼 배치는 표준 오류로 낸다.
 * ./puzzle        정상
 * ./puzzle wrap   행 경계를 넘는 실수를 일부러 넣은 실험 */

#define STATES 362880           /* 9! */
#define QCAP   65536            /* 원형 큐의 칸 수 */
#define UNSEEN 255

static const int fact[9] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};
static int wrap_bug = 0;

static int rank_of(const unsigned char *b)
{
    int r = 0;
    for (int i = 0; i < 9; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 9; j++)
            if (b[j] < b[i])
                smaller++;
        r += smaller * fact[i];
    }
    return r;
}

static void unrank(int r, unsigned char *b)
{
    unsigned char left[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    for (int i = 0; i < 9; i++) {
        int k = r / fact[i];
        r %= fact[i];
        b[i] = left[k];
        for (int j = k; j < 8 - i; j++)
            left[j] = left[j + 1];
    }
}

/* 빈칸이 p에 있을 때 옮겨 갈 수 있는 칸 */
static int neighbors(int p, int *out)
{
    int n = 0, row = p / 3, col = p % 3;
    if (row > 0)
        out[n++] = p - 3;
    if (row < 2)
        out[n++] = p + 3;
    if (col > 0 || (wrap_bug && p > 0))
        out[n++] = p - 1;
    if (col < 2 || (wrap_bug && p < 8))
        out[n++] = p + 1;
    return n;
}

static int blank_of(const unsigned char *b)
{
    int p = 0;
    while (b[p] != 0)
        p++;
    return p;
}

static void swap_cells(unsigned char *b, int p, int q)
{
    unsigned char t = b[p];
    b[p] = b[q];
    b[q] = t;
}

/* 빈칸을 뺀 조각 8개의 뒤집힌 쌍의 수가 홀수인가 */
static int odd_inversions(const unsigned char *b)
{
    int c = 0;
    for (int i = 0; i < 9; i++)
        for (int j = i + 1; j < 9; j++)
            if (b[i] && b[j] && b[i] > b[j])
                c ^= 1;
    return c;
}

static void check_moves(void)
{
    int bad_edge = 0, bad_back = 0;
    for (int p = 0; p < 9; p++) {
        int nb[4], n = neighbors(p, nb);
        for (int i = 0; i < n; i++) {
            int back[4], q = nb[i], m = neighbors(q, back), found = 0;
            if (abs(p / 3 - q / 3) + abs(p % 3 - q % 3) != 1)
                bad_edge++;
            for (int j = 0; j < m; j++)
                if (back[j] == p)
                    found = 1;
            if (!found)
                bad_back++;
        }
    }
    fprintf(stderr, "맞닿지 않은 칸으로 가는 이동 %d개, 되돌릴 수 없는 이동 %d개\n",
            bad_edge, bad_back);
}

int main(int argc, char **argv)
{
    static const unsigned char goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    long hist[256] = {0};
    long visited = 0, round_trip_bad = 0, parity_bad = 0;
    int head = 0, size = 0, peak = 0, far, longest;
    unsigned char b[9];
    uint8_t *dist;
    uint32_t *queue;

    if (argc > 1 && strcmp(argv[1], "wrap") == 0)
        wrap_bug = 1;

    dist = malloc(STATES * sizeof *dist);
    queue = malloc(QCAP * sizeof *queue);
    if (!dist || !queue) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }
    memset(dist, UNSEEN, STATES);

    far = rank_of(goal);
    dist[far] = 0;
    queue[0] = (uint32_t)far;
    size = peak = 1;

    while (size > 0) {
        int cur = (int)queue[head], p, n, nb[4];
        head = (head + 1) % QCAP;
        size--;
        visited++;
        hist[dist[cur]]++;
        far = cur;              /* 마지막에 꺼낸 배치가 가장 멀다 */

        unrank(cur, b);
        p = blank_of(b);
        n = neighbors(p, nb);
        for (int i = 0; i < n; i++) {
            int next;
            swap_cells(b, p, nb[i]);
            next = rank_of(b);
            swap_cells(b, p, nb[i]);
            if (dist[next] != UNSEEN)
                continue;
            if (size == QCAP) {
                fprintf(stderr, "큐가 넘쳤습니다\n");
                return 1;
            }
            dist[next] = (uint8_t)(dist[cur] + 1);
            queue[(head + size) % QCAP] = (uint32_t)next;
            if (++size > peak)
                peak = size;
        }
    }

    longest = dist[far];
    for (int d = 0; d <= longest; d++)
        printf("%d %ld\n", d, hist[d]);

    /* 여기부터는 검사와 기록 */
    fprintf(stderr, "방문 %ld, 최장 거리 %d\n", visited, longest);
    fprintf(stderr, "방문+거리 %zu바이트, 큐 %zu바이트(용량 %d칸, 최대 사용 %d칸), 합 %zu바이트\n",
            STATES * sizeof *dist, QCAP * sizeof *queue, QCAP, peak,
            STATES * sizeof *dist + QCAP * sizeof *queue);

    check_moves();
    for (int i = 0; i < STATES; i++) {
        unrank(i, b);
        if (rank_of(b) != i)
            round_trip_bad++;
        if ((dist[i] != UNSEEN) != !odd_inversions(b))
            parity_bad++;
    }
    fprintf(stderr, "번호 왕복 실패 %ld개, 홀짝성과 방문 여부 불일치 %ld개\n",
            round_trip_bad, parity_bad);

    unrank(far, b);
    fprintf(stderr, "가장 먼 배치: %d %d %d / %d %d %d / %d %d %d\n",
            b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
    fprintf(stderr, "미는 조각:");
    for (int d = longest; d > 0; d--) {
        int nb[4], p = blank_of(b), n = neighbors(p, nb);
        for (int i = 0; i < n; i++) {
            swap_cells(b, p, nb[i]);
            if (dist[rank_of(b)] == d - 1) {
                fprintf(stderr, " %d", b[p]);
                break;
            }
            swap_cells(b, p, nb[i]);
        }
    }
    fprintf(stderr, "\n도착: %s\n", memcmp(b, goal, 9) == 0 ? "목표와 일치" : "목표와 다름");

    free(queue);
    free(dist);
    return 0;
}
