/* 8-퍼즐의 모든 배치를 목표에서 거꾸로 너비 우선 탐색한다.
 *   ./puzzle          표준 출력: '거리 개수', 표준 오류: 메모리와 가장 먼 배치의 풀이
 *   ./puzzle --check  번호 매기기, 이동 되돌리기, 홀짝성 검사를 더 한다(결과는 표준 오류)
 *   ./puzzle --wrap   행 경계를 넘어가는 실수를 일부러 넣는다
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define STATES 362880           /* 9! */
#define QCAP   65536            /* 원형 큐의 칸 수 */
#define UNSEEN 255

static uint8_t  dist[STATES];   /* 거리. 255면 아직 방문하지 않음 */
static uint32_t queue[QCAP];

static const int fact[9] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};
static int wrap_bug = 0;

static int rank_of(const int b[9])
{
    int i, j, r = 0;
    for (i = 0; i < 9; i++) {
        int smaller = 0;
        for (j = i + 1; j < 9; j++)
            if (b[j] < b[i])
                smaller++;
        r += smaller * fact[i];
    }
    return r;
}

static void unrank(int r, int b[9])
{
    int left[9], i, j, n = 9;
    for (i = 0; i < 9; i++)
        left[i] = i;
    for (i = 0; i < 9; i++) {
        int q = r / fact[i];
        r %= fact[i];
        b[i] = left[q];
        n--;
        for (j = q; j < n; j++)
            left[j] = left[j + 1];
    }
}

/* 빈칸 z가 dir(위, 아래, 왼쪽, 오른쪽)로 갈 칸. 갈 수 없으면 -1 */
static int target(int z, int dir)
{
    switch (dir) {
    case 0: return z >= 3 ? z - 3 : -1;
    case 1: return z < 6 ? z + 3 : -1;
    case 2: return (wrap_bug ? z > 0 : z % 3 > 0) ? z - 1 : -1;
    default: return (wrap_bug ? z < 8 : z % 3 < 2) ? z + 1 : -1;
    }
}

static int blank_of(const int b[9])
{
    int z = 0;
    while (b[z] != 0)
        z++;
    return z;
}

static void swap_cells(int b[9], int x, int y)
{
    int t = b[x];
    b[x] = b[y];
    b[y] = t;
}

static void print_board(const int b[9])
{
    fprintf(stderr, "%d %d %d / %d %d %d / %d %d %d\n",
            b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
}

static void check_all(void)
{
    int r, i, j, dir, b[9];
    int bad_rank = 0, bad_undo = 0, bad_parity = 0;

    for (r = 0; r < STATES; r++) {
        int z, odd = 0, seen = 0;
        unrank(r, b);
        for (i = 0; i < 9; i++)
            seen |= 1 << b[i];
        if (seen != 511 || rank_of(b) != r)
            bad_rank++;
        z = blank_of(b);
        for (dir = 0; dir < 4; dir++) {
            int t = target(z, dir);
            if (t < 0)
                continue;
            /* 상하좌우로 맞닿은 칸인지, 반대 방향으로 돌아오는지 확인 */
            if (abs(t / 3 - z / 3) + abs(t % 3 - z % 3) != 1
                || target(t, dir ^ 1) != z)
                bad_undo++;
        }
        for (i = 0; i < 9; i++)
            for (j = i + 1; j < 9; j++)
                if (b[i] > b[j])
                    odd ^= 1;
        odd ^= (z / 3 + z % 3) & 1;
        if ((dist[r] != UNSEEN) != (odd == 0))
            bad_parity++;
    }
    fprintf(stderr, "검사: 번호 오류 %d, 이동 오류 %d, 홀짝성 불일치 %d\n",
            bad_rank, bad_undo, bad_parity);
}

int main(int argc, char **argv)
{
    static const char *tile_move[4] = {"아래", "위", "오른쪽", "왼쪽"};
    int b[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    long count[UNSEEN] = {0}, visited = 0;
    int head = 0, size = 0, peak = 0, far = 0, maxd = 0;
    int do_check = 0, i, r, d;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--wrap") == 0)
            wrap_bug = 1;
        else if (strcmp(argv[i], "--check") == 0)
            do_check = 1;
    }

    memset(dist, UNSEEN, sizeof dist);
    r = rank_of(b);
    dist[r] = 0;
    queue[0] = (uint32_t)r;
    size = peak = 1;

    while (size > 0) {
        int z, dir, cur = (int)queue[head];
        head = (head + 1) % QCAP;
        size--;
        unrank(cur, b);
        z = blank_of(b);
        for (dir = 0; dir < 4; dir++) {
            int next, t = target(z, dir);
            if (t < 0)
                continue;
            swap_cells(b, z, t);
            next = rank_of(b);
            swap_cells(b, z, t);
            if (dist[next] != UNSEEN)
                continue;
            if (size == QCAP) {
                fprintf(stderr, "대기열이 가득 찼습니다.\n");
                return 1;
            }
            dist[next] = (uint8_t)(dist[cur] + 1);
            queue[(head + size) % QCAP] = (uint32_t)next;
            size++;
            if (size > peak)
                peak = size;
        }
    }

    for (r = 0; r < STATES; r++) {
        if (dist[r] == UNSEEN)
            continue;
        visited++;
        count[dist[r]]++;
        if (dist[r] > maxd) {
            maxd = dist[r];
            far = r;
        }
    }
    for (d = 0; d <= maxd; d++)
        printf("%d %ld\n", d, count[d]);

    fprintf(stderr, "방문한 배치 %ld, 최장 거리 %d\n", visited, maxd);
    fprintf(stderr, "거리(방문 겸용) %zu + 대기열 %zu = %zu바이트\n",
            sizeof dist, sizeof queue, sizeof dist + sizeof queue);
    fprintf(stderr, "대기열 최대 사용 %d칸 / 용량 %d칸\n", peak, QCAP);

    /* 가장 먼 배치에서 거리가 1씩 줄어드는 이웃을 따라간다. */
    unrank(far, b);
    fprintf(stderr, "가장 먼 배치: ");
    print_board(b);
    fprintf(stderr, "미는 조각과 방향:");
    for (d = maxd; d > 0; d--) {
        int z = blank_of(b), dir;
        for (dir = 0; dir < 4; dir++) {
            int t = target(z, dir);
            if (t < 0)
                continue;
            swap_cells(b, z, t);
            if (dist[rank_of(b)] == d - 1) {
                fprintf(stderr, " %d%s", b[z], tile_move[dir]);
                break;
            }
            swap_cells(b, z, t);
        }
    }
    fprintf(stderr, "\n도착한 배치: ");
    print_board(b);

    if (do_check)
        check_all();
    return 0;
}
