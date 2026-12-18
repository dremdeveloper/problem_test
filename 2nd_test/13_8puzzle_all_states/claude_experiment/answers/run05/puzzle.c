/*
 * ./puzzle      거리마다 배치 수를 표준 출력으로 낸다.
 * ./puzzle -v   검사 결과, 메모리, 가장 먼 배치와 최단 이동을 표준 오류로 더 낸다.
 * ./puzzle -w   행 경계를 넘어가는 실수를 일부러 넣는다(-v와 함께 쓸 수 있다).
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define STATES 362880u          /* 9! */
#define QCAP   65536u           /* 원형 큐 칸 수 */

static int8_t   dist[STATES];   /* -1이면 미방문: 방문 표시와 거리를 겸한다 */
static uint32_t queue[QCAP];

static int wrap_bug = 0;

/* 배치 -> 0..9!-1 (뒤쪽에 남은 더 작은 수의 개수를 자릿수로 쓴다) */
static uint32_t rank_board(const int a[9])
{
    uint32_t r = 0;
    int i, j;

    for (i = 0; i < 9; i++) {
        int c = 0;
        for (j = i + 1; j < 9; j++)
            if (a[j] < a[i])
                c++;
        r = r * (uint32_t)(9 - i) + (uint32_t)c;
    }
    return r;
}

static void unrank_board(uint32_t r, int a[9])
{
    int d[9], left[9], i, j;

    for (i = 8; i >= 0; i--) {
        d[i] = (int)(r % (uint32_t)(9 - i));
        r /= (uint32_t)(9 - i);
    }
    for (i = 0; i < 9; i++)
        left[i] = i;
    for (i = 0; i < 9; i++) {
        a[i] = left[d[i]];
        for (j = d[i]; j < 8 - i; j++)
            left[j] = left[j + 1];
    }
}

/* 빈칸이 b일 때 빈칸이 갈 수 있는 칸 */
static int next_cells(int b, int out[4])
{
    int n = 0;

    if (b >= 3)
        out[n++] = b - 3;
    if (b <= 5)
        out[n++] = b + 3;
    if (b > 0 && (b % 3 != 0 || wrap_bug))
        out[n++] = b - 1;
    if (b < 8 && (b % 3 != 2 || wrap_bug))
        out[n++] = b + 1;
    return n;
}

static int find_blank(const int a[9])
{
    int b = 0;

    while (a[b] != 0)
        b++;
    return b;
}

static void swap_cells(int a[9], int x, int y)
{
    int t = a[x];
    a[x] = a[y];
    a[y] = t;
}

static void check_all(void)
{
    uint32_t r, bad_rank = 0, bad_parity = 0;
    int b, i, j, a[9], bad_move = 0;

    for (r = 0; r < STATES; r++) {
        int inv = 0;
        unrank_board(r, a);
        if (rank_board(a) != r)
            bad_rank++;
        for (i = 0; i < 9; i++)
            for (j = i + 1; j < 9; j++)
                if (a[i] != 0 && a[j] != 0 && a[i] > a[j])
                    inv++;
        if ((inv % 2 == 0) != (dist[r] >= 0))
            bad_parity++;
    }
    for (b = 0; b < 9; b++) {
        int to[4], back[4], n = next_cells(b, to);
        for (i = 0; i < n; i++) {
            int m = next_cells(to[i], back), ok = 0;
            int dr = b / 3 - to[i] / 3, dc = b % 3 - to[i] % 3;
            for (j = 0; j < m; j++)
                if (back[j] == b)
                    ok = 1;
            if (!ok || dr * dr + dc * dc != 1)
                bad_move++;
        }
    }
    fprintf(stderr, "번호 왕복 실패 %u, 홀짝성 불일치 %u, 잘못된 이동 %d\n",
            (unsigned)bad_rank, (unsigned)bad_parity, bad_move);
}

static void print_path(uint32_t cur)
{
    int a[9], i;

    unrank_board(cur, a);
    fprintf(stderr, "가장 먼 배치:");
    for (i = 0; i < 9; i++)
        fprintf(stderr, " %d", a[i]);
    fprintf(stderr, "\n움직일 조각:");
    while (dist[cur] > 0) {
        int to[4], b = find_blank(a), n = next_cells(b, to);
        for (i = 0; i < n; i++) {
            uint32_t nx;
            int tile = a[to[i]];
            swap_cells(a, b, to[i]);
            nx = rank_board(a);
            if (dist[nx] == dist[cur] - 1) {
                fprintf(stderr, " %d", tile);
                cur = nx;
                break;
            }
            swap_cells(a, b, to[i]);
        }
        if (i == n) {
            fprintf(stderr, " (경로 복원 실패)");
            break;
        }
    }
    fprintf(stderr, "\n");
}

int main(int argc, char **argv)
{
    int a[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t head = 0, size = 0, peak = 0, visited = 0, start, far_state;
    uint32_t count[128] = {0};
    int verbose = 0, i, maxd = 0;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0)
            verbose = 1;
        else if (strcmp(argv[i], "-w") == 0)
            wrap_bug = 1;
    }

    memset(dist, -1, sizeof dist);
    start = rank_board(a);
    far_state = start;
    dist[start] = 0;
    queue[0] = start;
    size = peak = 1;

    while (size > 0) {
        uint32_t cur = queue[head];
        int to[4], b, n;

        head = (head + 1) % QCAP;
        size--;
        visited++;
        count[(int)dist[cur]]++;
        if (dist[cur] > maxd) {
            maxd = dist[cur];
            far_state = cur;
        }

        unrank_board(cur, a);
        b = find_blank(a);
        n = next_cells(b, to);
        for (i = 0; i < n; i++) {
            uint32_t nx;
            swap_cells(a, b, to[i]);
            nx = rank_board(a);
            swap_cells(a, b, to[i]);
            if (dist[nx] >= 0)
                continue;
            if (size == QCAP) {
                fprintf(stderr, "큐가 가득 찼습니다.\n");
                return 1;
            }
            dist[nx] = (int8_t)(dist[cur] + 1);
            queue[(head + size) % QCAP] = nx;
            size++;
            if (size > peak)
                peak = size;
        }
    }

    for (i = 0; i <= maxd; i++)
        printf("%d %u\n", i, (unsigned)count[i]);

    if (verbose) {
        fprintf(stderr, "방문 %u, 최장 거리 %d\n", (unsigned)visited, maxd);
        fprintf(stderr, "큐 최대 사용 %u칸 / 확보 %u칸\n", (unsigned)peak, (unsigned)QCAP);
        fprintf(stderr, "메모리 %zu + %zu = %zu바이트\n",
                sizeof dist, sizeof queue, sizeof dist + sizeof queue);
        check_all();
        print_path(far_state);
    }
    return 0;
}
