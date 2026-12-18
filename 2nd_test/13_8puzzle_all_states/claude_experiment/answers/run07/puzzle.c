/* 8-퍼즐의 모든 배치를 목표에서 거꾸로 너비 우선 탐색한다.
 * 표준 출력: 줄마다 '거리 개수'
 * 표준 오류: 메모리, 대기열 최대 사용량, 검증 결과, 가장 먼 배치와 최단 이동 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STATES   362880u        /* 9! */
#define QCAP     65536u         /* 2의 거듭제곱, 원형 대기열 */
#define UNSEEN   255u
#define MAXDIST  64

static const int DR[4] = { -1, 1, 0, 0 };
static const int DC[4] = { 0, 0, -1, 1 };

/* 배치 -> 0..9!-1 (레머 코드) */
static unsigned rank_board(const unsigned char *b)
{
    unsigned r = 0;
    int i, j;

    for (i = 0; i < 9; i++) {
        unsigned c = 0;
        for (j = i + 1; j < 9; j++)
            c += b[j] < b[i];
        r = r * (unsigned)(9 - i) + c;
    }
    return r;
}

/* 번호 -> 배치 */
static void unrank_board(unsigned r, unsigned char *b)
{
    unsigned char rest[9];
    unsigned c[9];
    int i, j;

    for (i = 8; i >= 0; i--) {
        c[i] = r % (unsigned)(9 - i);
        r /= (unsigned)(9 - i);
    }
    for (i = 0; i < 9; i++)
        rest[i] = (unsigned char)i;
    for (i = 0; i < 9; i++) {
        b[i] = rest[c[i]];
        for (j = (int)c[i]; j < 8 - i; j++)
            rest[j] = rest[j + 1];
    }
}

static int find_blank(const unsigned char *b)
{
    int i = 0;
    while (b[i] != 0)
        i++;
    return i;
}

/* 빈칸을 방향 k로 옮긴 자리. 판을 벗어나면 -1 (행과 열을 따로 검사한다) */
static int step(int pos, int k)
{
    int r = pos / 3 + DR[k], c = pos % 3 + DC[k];
    if (r < 0 || r > 2 || c < 0 || c > 2)
        return -1;
    return r * 3 + c;
}

static void swap_cells(unsigned char *b, int x, int y)
{
    unsigned char t = b[x];
    b[x] = b[y];
    b[y] = t;
}

/* 빈칸을 뺀 조각들의 반전 수가 짝수인가 */
static int even_inversions(const unsigned char *b)
{
    int i, j, inv = 0;
    for (i = 0; i < 9; i++)
        for (j = i + 1; j < 9; j++)
            if (b[i] != 0 && b[j] != 0 && b[i] > b[j])
                inv++;
    return inv % 2 == 0;
}

static void print_board(const unsigned char *b)
{
    fprintf(stderr, "%d %d %d / %d %d %d / %d %d %d\n",
            b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
}

int main(void)
{
    static const unsigned char goal[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    unsigned char *dist = malloc(STATES * sizeof *dist);    /* 방문 표시 겸용 */
    unsigned *queue = malloc(QCAP * sizeof *queue);
    unsigned long count[MAXDIST] = { 0 };
    unsigned char b[9];
    unsigned head = 0, used = 0, peak = 0, visited = 0, far_id, s;
    unsigned bad_rank = 0, bad_parity = 0;
    int maxd = 0, d, k;

    if (dist == NULL || queue == NULL) {
        fprintf(stderr, "메모리 부족\n");
        return 1;
    }

    /* 번호 매기기가 빈틈없고 되돌릴 수 있는지 먼저 확인한다 */
    for (s = 0; s < STATES; s++) {
        unrank_board(s, b);
        if (rank_board(b) != s)
            bad_rank++;
    }
    if (bad_rank != 0) {
        fprintf(stderr, "번호 매기기 오류 %u건\n", bad_rank);
        return 1;
    }

    memset(dist, UNSEEN, STATES);
    far_id = rank_board(goal);
    dist[far_id] = 0;
    queue[0] = far_id;
    used = peak = 1;

    while (used > 0) {
        unsigned id = queue[head];
        int pos;

        head = (head + 1) & (QCAP - 1);
        used--;
        unrank_board(id, b);
        pos = find_blank(b);
        d = dist[id];
        visited++;
        count[d]++;
        if (d > maxd) {
            maxd = d;
            far_id = id;
        }
        for (k = 0; k < 4; k++) {
            int np = step(pos, k);
            unsigned nid;
            if (np < 0)
                continue;
            swap_cells(b, pos, np);
            nid = rank_board(b);
            swap_cells(b, pos, np);         /* 되돌린다 */
            if (dist[nid] != UNSEEN)
                continue;
            if (used == QCAP) {
                fprintf(stderr, "대기열이 넘쳤습니다\n");
                return 1;
            }
            dist[nid] = (unsigned char)(d + 1);
            queue[(head + used) & (QCAP - 1)] = nid;
            used++;
            if (used > peak)
                peak = used;
        }
    }

    for (d = 0; d <= maxd; d++)
        printf("%d %lu\n", d, count[d]);

    /* 홀짝성과 방문 여부가 모든 배치에서 일치하는지 확인 */
    for (s = 0; s < STATES; s++) {
        unrank_board(s, b);
        if (even_inversions(b) != (dist[s] != UNSEEN))
            bad_parity++;
    }

    fprintf(stderr, "방문 %u, 최장 거리 %d, 홀짝성 불일치 %u\n",
            visited, maxd, bad_parity);
    fprintf(stderr, "거리(방문 겸용) %lu + 대기열 %lu = %lu바이트, 대기열 최대 사용 %u칸 / 용량 %u칸\n",
            (unsigned long)(STATES * sizeof *dist),
            (unsigned long)(QCAP * sizeof *queue),
            (unsigned long)(STATES * sizeof *dist + QCAP * sizeof *queue),
            peak, QCAP);

    /* 가장 먼 배치에서 거리가 1씩 줄어드는 이웃만 따라간다 */
    unrank_board(far_id, b);
    fprintf(stderr, "가장 먼 배치: ");
    print_board(b);
    fprintf(stderr, "미는 조각: ");
    for (d = maxd; d > 0; d--) {
        int pos = find_blank(b);
        for (k = 0; k < 4; k++) {
            int np = step(pos, k);
            if (np < 0)
                continue;
            swap_cells(b, pos, np);
            if (dist[rank_board(b)] == d - 1) {
                fprintf(stderr, "%d ", b[pos]);
                break;
            }
            swap_cells(b, pos, np);
        }
    }
    fprintf(stderr, "\n도착: ");
    print_board(b);

    free(queue);
    free(dist);
    return 0;
}
