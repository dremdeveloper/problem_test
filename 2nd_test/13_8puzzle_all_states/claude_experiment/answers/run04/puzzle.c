/*
 * 8-퍼즐 전체 탐색
 *   ./puzzle            거리마다 '거리 개수'를 표준 출력에 출력
 *   ./puzzle -v         검사 결과, 대기열 최대 사용량, 가장 먼 배치를 표준 오류에 추가
 *   ./puzzle -w         행 경계를 넘어가는 실수를 일부러 넣고 실행 (-v와 함께 써도 됨)
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define STATES 362880           /* 9! */
#define QCAP   65536            /* 원형 대기열 칸 수 */
#define NONE   255

static uint8_t  dist[STATES];   /* 방문 표시를 겸한다: 255면 미방문 */
static uint32_t queue[QCAP];

static int rank_perm(const int p[9])
{
    int r = 0, i, j;

    for (i = 0; i < 9; i++) {
        int c = 0;
        for (j = i + 1; j < 9; j++)
            if (p[j] < p[i])
                c++;
        r = r * (9 - i) + c;
    }
    return r;
}

static void unrank_perm(int r, int p[9])
{
    int c[9], used[9] = {0}, i, x;

    for (i = 8; i >= 0; i--) {
        c[i] = r % (9 - i);
        r /= 9 - i;
    }
    for (i = 0; i < 9; i++) {
        int k = c[i];
        for (x = 0; x < 9; x++) {
            if (used[x])
                continue;
            if (k-- == 0)
                break;
        }
        used[x] = 1;
        p[i] = x;
    }
}

/* 빈칸 위치 z에서 갈 수 있는 위치. wrap이면 좌우 경계를 검사하지 않는다(실수). */
static int moves(int z, int wrap, int out[4])
{
    int n = 0;

    if (z >= 3) out[n++] = z - 3;
    if (z < 6)  out[n++] = z + 3;
    if (wrap ? z > 0 : z % 3 > 0) out[n++] = z - 1;
    if (wrap ? z < 8 : z % 3 < 2) out[n++] = z + 1;
    return n;
}

static int find_blank(const int p[9])
{
    int z = 0;

    while (p[z] != 0)
        z++;
    return z;
}

static void swap_int(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

static void details(int far_state, int max_queue, int wrap)
{
    int p[9], out[4], i, j, r, bad_rank = 0, bad_parity = 0, bad_undo = 0;

    for (r = 0; r < STATES; r++) {
        int inv = 0, z, n;

        unrank_perm(r, p);
        if (rank_perm(p) != r)
            bad_rank++;
        for (i = 0; i < 9; i++)
            for (j = i + 1; j < 9; j++)
                if (p[i] && p[j] && p[i] > p[j])
                    inv++;
        if ((inv % 2 == 0) != (dist[r] != NONE))
            bad_parity++;
        z = find_blank(p);
        n = moves(z, wrap, out);
        for (i = 0; i < n; i++) {
            int dr = out[i] / 3 - z / 3, dc = out[i] % 3 - z % 3;
            if (dr * dr + dc * dc != 1)
                bad_undo++;         /* 맞닿지 않은 칸으로 이동 */
        }
    }
    fprintf(stderr, "번호 왕복 실패 %d, 홀짝성 불일치 %d, 맞닿지 않은 이동 %d\n",
            bad_rank, bad_parity, bad_undo);
    fprintf(stderr, "대기열 최대 사용 %d칸 / 확보 %d칸\n", max_queue, QCAP);
    fprintf(stderr, "방문·거리 %zu + 대기열 %zu = %zu바이트\n",
            sizeof(dist), sizeof(queue), sizeof(dist) + sizeof(queue));

    unrank_perm(far_state, p);
    fprintf(stderr, "가장 먼 배치(거리 %d):", dist[far_state]);
    for (i = 0; i < 9; i++)
        fprintf(stderr, "%s%d", i && i % 3 == 0 ? " / " : " ", p[i]);
    fprintf(stderr, "\n빈칸으로 미는 조각:");
    r = far_state;
    while (dist[r] != 0) {
        int z = find_blank(p), n = moves(z, wrap, out), next = -1;

        for (i = 0; i < n; i++) {
            int q;
            swap_int(&p[z], &p[out[i]]);
            q = rank_perm(p);
            if (dist[q] == dist[r] - 1) {
                next = q;
                fprintf(stderr, " %d", p[z]);
                break;
            }
            swap_int(&p[z], &p[out[i]]);
        }
        if (next < 0) {
            fprintf(stderr, " (경로 복원 실패)");
            break;
        }
        r = next;
    }
    fprintf(stderr, "\n");
}

int main(int argc, char **argv)
{
    int goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t count[NONE + 1] = {0};
    uint32_t head = 0, tail = 0;    /* 넣고 뺀 누적 횟수 */
    int verbose = 0, wrap = 0, far_state, max_queue = 1, i, d;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) verbose = 1;
        if (strcmp(argv[i], "-w") == 0) wrap = 1;
    }

    memset(dist, NONE, sizeof(dist));
    far_state = rank_perm(goal);
    dist[far_state] = 0;
    queue[tail++ % QCAP] = (uint32_t)far_state;

    while (head != tail) {
        int cur = (int)queue[head++ % QCAP];
        int p[9], out[4], z, n;

        count[dist[cur]]++;
        far_state = cur;            /* 마지막에 꺼낸 배치가 가장 멀다 */
        unrank_perm(cur, p);
        z = find_blank(p);
        n = moves(z, wrap, out);
        for (i = 0; i < n; i++) {
            int next;

            swap_int(&p[z], &p[out[i]]);
            next = rank_perm(p);
            swap_int(&p[z], &p[out[i]]);
            if (dist[next] != NONE)
                continue;
            if (tail - head == QCAP) {
                fprintf(stderr, "대기열이 가득 찼습니다.\n");
                return 1;
            }
            dist[next] = (uint8_t)(dist[cur] + 1);
            queue[tail++ % QCAP] = (uint32_t)next;
            if ((int)(tail - head) > max_queue)
                max_queue = (int)(tail - head);
        }
    }

    for (d = 0; d < NONE && count[d] > 0; d++)
        printf("%d %u\n", d, count[d]);
    if (verbose)
        details(far_state, max_queue, wrap);
    return 0;
}
