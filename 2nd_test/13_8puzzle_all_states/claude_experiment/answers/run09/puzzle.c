/* 사용법
 *   ./puzzle         거리별 배치 수 출력
 *   ./puzzle wrap    행 경계를 넘어가는 실수를 일부러 넣고 같은 출력
 *   ./puzzle far     가장 먼 배치와 목표까지의 최단 이동 출력
 *   ./puzzle check   번호 매기기, 이동, 홀짝성 검사와 대기열 최대 사용량 출력 */
#include <stdio.h>
#include <string.h>

#define STATES 362880       /* 9! */
#define QCAP   65536        /* 원형 대기열 칸 수 */
#define UNSEEN 255

static unsigned char dist[STATES];      /* 362,880바이트. 방문 표시를 겸함 */
static unsigned int  queue[QCAP];       /* 262,144바이트 */

static const int fact[9] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

static int rank_board(const int b[9])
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

static void unrank_board(int r, int b[9])
{
    int left[9], n = 9, i, j;

    for (i = 0; i < 9; i++)
        left[i] = i;
    for (i = 0; i < 9; i++) {
        int k = r / fact[i];
        r %= fact[i];
        b[i] = left[k];
        for (j = k; j + 1 < n; j++)
            left[j] = left[j + 1];
        n--;
    }
}

static int find_blank(const int b[9])
{
    int p = 0;

    while (b[p] != 0)
        p++;
    return p;
}

/* 빈칸이 p에 있을 때 갈 수 있는 칸. wrap이면 행 경계 검사를 빼먹습니다. */
static int neighbors(int p, int wrap, int out[4])
{
    int n = 0;

    if (p >= 3)
        out[n++] = p - 3;
    if (p < 6)
        out[n++] = p + 3;
    if (wrap ? p > 0 : p % 3 != 0)
        out[n++] = p - 1;
    if (wrap ? p < 8 : p % 3 != 2)
        out[n++] = p + 1;
    return n;
}

static void swap_cells(int b[9], int p, int q)
{
    int t = b[p];
    b[p] = b[q];
    b[q] = t;
}

/* 대기열에 동시에 들어 있던 최대 개수를 돌려줍니다. 넘치면 -1 */
static int bfs(int wrap)
{
    int b[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    int out[4], head = 0, size = 0, peak = 1, s;

    memset(dist, UNSEEN, sizeof(dist));
    s = rank_board(b);
    dist[s] = 0;
    queue[0] = (unsigned int)s;
    size = 1;

    while (size > 0) {
        int cur = (int)queue[head], p, n, i;

        head = (head + 1) % QCAP;
        size--;
        unrank_board(cur, b);
        p = find_blank(b);
        n = neighbors(p, wrap, out);
        for (i = 0; i < n; i++) {
            int next;

            swap_cells(b, p, out[i]);
            next = rank_board(b);
            swap_cells(b, p, out[i]);
            if (dist[next] != UNSEEN)
                continue;
            if (size == QCAP)
                return -1;
            dist[next] = (unsigned char)(dist[cur] + 1);
            queue[(head + size) % QCAP] = (unsigned int)next;
            size++;
            if (size > peak)
                peak = size;
        }
    }
    return peak;
}

static void print_counts(void)
{
    int count[256] = {0}, s, d;

    for (s = 0; s < STATES; s++)
        count[dist[s]]++;
    for (d = 0; d < UNSEEN && count[d] > 0; d++)
        printf("%d %d\n", d, count[d]);
}

static void print_farthest(void)
{
    int b[9], out[4], s, best = 0, d = -1, i, n, p;

    for (s = 0; s < STATES; s++)
        if (dist[s] != UNSEEN && (int)dist[s] > d) {
            d = dist[s];
            best = s;
        }
    unrank_board(best, b);
    printf("거리 %d인 배치: %d %d %d / %d %d %d / %d %d %d\n", d,
           b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
    printf("빈칸으로 미는 조각:");
    while (d > 0) {
        p = find_blank(b);
        n = neighbors(p, 0, out);
        for (i = 0; i < n; i++) {
            swap_cells(b, p, out[i]);
            if (dist[rank_board(b)] == d - 1) {
                printf(" %d", b[p]);
                break;
            }
            swap_cells(b, p, out[i]);
        }
        d--;
    }
    printf("\n");
}

static void run_checks(int peak)
{
    int b[9], out[4], back[4], s, i, j, n, m, p;
    int bad_rank = 0, bad_move = 0, bad_parity = 0, visited = 0;

    for (s = 0; s < STATES; s++) {
        int inv = 0;

        unrank_board(s, b);
        if (rank_board(b) != s)
            bad_rank++;
        for (i = 0; i < 9; i++)
            for (j = i + 1; j < 9; j++)
                if (b[i] != 0 && b[j] != 0 && b[i] > b[j])
                    inv++;
        if ((inv % 2 == 0) != (dist[s] != UNSEEN))
            bad_parity++;
        if (dist[s] != UNSEEN)
            visited++;
    }
    for (p = 0; p < 9; p++) {
        n = neighbors(p, 0, out);
        for (i = 0; i < n; i++) {
            int q = out[i], found = 0;
            int dr = p / 3 - q / 3, dc = p % 3 - q % 3;

            m = neighbors(q, 0, back);
            for (j = 0; j < m; j++)
                if (back[j] == p)
                    found = 1;
            if (!found || dr * dr + dc * dc != 1)
                bad_move++;
        }
    }
    printf("번호 매기기 오류 %d, 이동 오류 %d, 홀짝성 불일치 %d\n",
           bad_rank, bad_move, bad_parity);
    printf("방문한 배치 %d, 대기열 최대 사용 %d칸 / 확보 %d칸\n",
           visited, peak, QCAP);
    printf("방문 겸 거리 %zu + 대기열 %zu = %zu바이트\n",
           sizeof(dist), sizeof(queue), sizeof(dist) + sizeof(queue));
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";
    int peak = bfs(strcmp(mode, "wrap") == 0);

    if (peak < 0) {
        fprintf(stderr, "대기열이 넘쳤습니다.\n");
        return 1;
    }
    if (strcmp(mode, "far") == 0)
        print_farthest();
    else if (strcmp(mode, "check") == 0)
        run_checks(peak);
    else
        print_counts();
    return 0;
}
