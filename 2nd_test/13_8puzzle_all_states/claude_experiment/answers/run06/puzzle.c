#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define CELLS 9
#define STATES 362880u      /* 9! */
#define QUEUE_CAP 65536u    /* 원형 큐의 칸 수 */
#define UNSEEN 255

/* 탐색용 메모리: 362,880 + 262,144 = 625,024바이트 */
static uint8_t dist[STATES];        /* 거리 겸 방문 표시(255는 미방문) */
static uint32_t queue[QUEUE_CAP];   /* 원형 큐 */

/* 순열을 0 ~ 9!-1 의 번호로 바꾼다(사전순). */
static uint32_t rank_board(const int p[CELLS])
{
    uint32_t r = 0;
    int i, j;

    for (i = 0; i < CELLS; i++) {
        uint32_t smaller = 0;

        for (j = i + 1; j < CELLS; j++)
            if (p[j] < p[i])
                smaller++;
        r = r * (uint32_t)(CELLS - i) + smaller;
    }
    return r;
}

static void unrank_board(uint32_t r, int p[CELLS])
{
    int i, j;

    for (i = CELLS - 1; i >= 0; i--) {
        p[i] = (int)(r % (uint32_t)(CELLS - i));
        r /= (uint32_t)(CELLS - i);
        for (j = i + 1; j < CELLS; j++)
            if (p[j] >= p[i])
                p[j]++;
    }
}

static int find_blank(const int p[CELLS])
{
    int b = 0;

    while (p[b] != 0)
        b++;
    return b;
}

/* 칸 b의 상하좌우 이웃을 out에 담고 개수를 돌려준다. */
static int neighbors(int b, int out[4])
{
    int n = 0;

    if (b / 3 > 0)
        out[n++] = b - 3;
    if (b / 3 < 2)
        out[n++] = b + 3;
    if (b % 3 > 0)
        out[n++] = b - 1;
    if (b % 3 < 2)
        out[n++] = b + 1;
    return n;
}

static void swap_cells(int p[CELLS], int a, int b)
{
    int t = p[a];

    p[a] = p[b];
    p[b] = t;
}

/* 탐색 결과 검사와 가장 먼 배치의 풀이. 표준 오류로 출력한다. */
static int report(uint32_t peak)
{
    uint32_t s, far = 0, visited = 0;
    int p[CELLS], nb[4], i, j, n, b;

    for (s = 0; s < STATES; s++) {
        int inversions = 0, seen = dist[s] != UNSEEN;

        unrank_board(s, p);
        if (rank_board(p) != s) {
            fprintf(stderr, "번호 %u가 되돌아오지 않음\n", (unsigned)s);
            return 1;
        }
        for (i = 0; i < CELLS; i++)
            for (j = i + 1; j < CELLS; j++)
                if (p[i] > p[j])
                    inversions++;
        if (((inversions + find_blank(p)) % 2 == 0) != seen) {
            fprintf(stderr, "홀짝성과 방문 여부가 다름: %u\n", (unsigned)s);
            return 1;
        }
        if (seen) {
            visited++;
            if (dist[far] == UNSEEN || dist[s] > dist[far])
                far = s;
        }
    }
    fprintf(stderr, "방문 %u, 큐 최대 사용 %u칸 / 용량 %u칸\n",
            (unsigned)visited, (unsigned)peak, (unsigned)QUEUE_CAP);

    unrank_board(far, p);
    fprintf(stderr, "가장 먼 배치:");
    for (i = 0; i < CELLS; i++)
        fprintf(stderr, " %d", p[i]);
    fprintf(stderr, " (거리 %d)\n미는 조각:", dist[far]);
    while (dist[far] > 0) {
        b = find_blank(p);
        n = neighbors(b, nb);
        for (i = 0; i < n; i++) {
            uint32_t next;

            swap_cells(p, b, nb[i]);
            next = rank_board(p);
            if (dist[next] + 1 == dist[far]) {
                fprintf(stderr, " %d", p[b]);
                far = next;
                break;
            }
            swap_cells(p, b, nb[i]);
        }
        if (i == n)
            return 1;
    }
    fprintf(stderr, "\n");
    return 0;
}

int main(int argc, char **argv)
{
    static const int goal[CELLS] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t count[256] = {0};
    uint32_t head = 0, tail = 0, used = 0, peak = 0, s;
    int d;

    memset(dist, UNSEEN, sizeof dist);
    s = rank_board(goal);
    dist[s] = 0;
    queue[tail] = s;
    tail = (tail + 1) % QUEUE_CAP;
    used = peak = 1;

    while (used > 0) {
        int p[CELLS], nb[4], i, n, b;
        uint32_t cur = queue[head];

        head = (head + 1) % QUEUE_CAP;
        used--;
        count[dist[cur]]++;
        unrank_board(cur, p);
        b = find_blank(p);
        n = neighbors(b, nb);
        for (i = 0; i < n; i++) {
            uint32_t next;

            swap_cells(p, b, nb[i]);
            next = rank_board(p);
            swap_cells(p, b, nb[i]);
            if (dist[next] != UNSEEN)
                continue;
            if (used == QUEUE_CAP) {
                fprintf(stderr, "큐 용량 부족\n");
                return 1;
            }
            dist[next] = (uint8_t)(dist[cur] + 1);
            queue[tail] = next;
            tail = (tail + 1) % QUEUE_CAP;
            used++;
            if (used > peak)
                peak = used;
        }
    }

    for (d = 0; d < UNSEEN && count[d] > 0; d++)
        printf("%d %u\n", d, (unsigned)count[d]);

    if (argc > 1 && strcmp(argv[1], "--check") == 0)
        return report(peak);
    return 0;
}
