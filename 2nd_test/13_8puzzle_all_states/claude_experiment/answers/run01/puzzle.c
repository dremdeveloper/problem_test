#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define STATES 362880      /* 9! */
#define QCAP 65536         /* 원형 큐 칸 수 */
#define UNSEEN 0xFF

static uint8_t dist[STATES];   /* 362,880바이트. UNSEEN이면 방문 전 */
static uint32_t queue_[QCAP];  /* 262,144바이트 */

/* 순열 -> 0 ~ 9!-1. 각 칸에서 뒤에 남은 더 작은 수의 개수를 자릿수로 쓴다. */
static int rank_board(const uint8_t *p)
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

static void unrank_board(int r, uint8_t *p)
{
    int c[9];
    int used = 0;
    for (int i = 8; i >= 0; i--) {
        c[i] = r % (9 - i);
        r /= 9 - i;
    }
    for (int i = 0; i < 9; i++) {
        int k = c[i];
        for (int v = 0; v < 9; v++) {
            if (used >> v & 1)
                continue;
            if (k-- == 0) {
                p[i] = (uint8_t)v;
                used |= 1 << v;
                break;
            }
        }
    }
}

static int find_blank(const uint8_t *p)
{
    int z = 0;
    while (p[z] != 0)
        z++;
    return z;
}

/* 빈칸 z를 dir(상, 하, 좌, 우)로 옮긴 칸. 판을 벗어나면 -1 */
static int target(int z, int dir)
{
    int r = z / 3, c = z % 3;
    switch (dir) {
    case 0: r--; break;
    case 1: r++; break;
    case 2: c--; break;
    default: c++; break;
    }
    if (r < 0 || r > 2 || c < 0 || c > 2)
        return -1;
    return r * 3 + c;
}

static void swap_cells(uint8_t *p, int a, int b)
{
    uint8_t t = p[a];
    p[a] = p[b];
    p[b] = t;
}

/* 빈칸을 뺀 조각 사이의 뒤집힌 쌍이 짝수 개인가 */
static int even_inversions(const uint8_t *p)
{
    int inv = 0;
    for (int i = 0; i < 9; i++)
        for (int j = i + 1; j < 9; j++)
            if (p[i] && p[j] && p[i] > p[j])
                inv++;
    return inv % 2 == 0;
}

int main(void)
{
    static const uint8_t goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    int count[256] = {0};
    int visited = 0, maxd = 0, far = 0, bad = 0;
    uint32_t head = 0, used = 0, peak = 0;
    uint8_t p[9];

    /* 1. 번호 매기기 검증: 모든 번호가 서로 다른 순열과 짝을 이루는가 */
    for (int r = 0; r < STATES; r++) {
        unrank_board(r, p);
        if (rank_board(p) != r)
            bad++;
    }
    if (bad) {
        fprintf(stderr, "번호 매기기 오류 %d개\n", bad);
        return 1;
    }

    /* 2. 목표에서 시작하는 너비 우선 탐색 */
    memset(dist, UNSEEN, sizeof(dist));
    far = rank_board(goal);
    dist[far] = 0;
    queue_[0] = (uint32_t)far;
    used = peak = 1;
    while (used > 0) {
        int cur = (int)queue_[head];
        int z;
        head = (head + 1) % QCAP;
        used--;
        unrank_board(cur, p);
        z = find_blank(p);
        count[dist[cur]]++;
        visited++;
        if (dist[cur] > maxd) {
            maxd = dist[cur];
            far = cur;
        }
        for (int d = 0; d < 4; d++) {
            int t = target(z, d), nx;
            if (t < 0)
                continue;
            swap_cells(p, z, t);
            nx = rank_board(p);
            swap_cells(p, z, t);
            if (dist[nx] != UNSEEN)
                continue;
            dist[nx] = (uint8_t)(dist[cur] + 1);
            if (used == QCAP) {
                fprintf(stderr, "큐가 가득 찼습니다\n");
                return 1;
            }
            queue_[(head + used) % QCAP] = (uint32_t)nx;
            used++;
            if (used > peak)
                peak = used;
        }
    }

    for (int d = 0; d <= maxd; d++)
        printf("%d %d\n", d, count[d]);

    /* 3. 검사와 부가 정보는 표준 오류로 내보낸다 */
    for (int r = 0; r < STATES; r++) {
        int z;
        unrank_board(r, p);
        if (even_inversions(p) != (dist[r] != UNSEEN))
            bad++; /* 홀짝성과 방문 여부가 다르다 */
        if (dist[r] == UNSEEN)
            continue;
        z = find_blank(p);
        for (int d = 0; d < 4; d++) {
            int t = target(z, d), nx, diff;
            if (t < 0)
                continue;
            if (target(t, d ^ 1) != z)
                bad++; /* 반대 방향으로 되돌아오지 않는다 */
            if (t / 3 != z / 3 && t % 3 != z % 3)
                bad++; /* 행과 열이 함께 바뀌었다 */
            swap_cells(p, z, t);
            nx = rank_board(p);
            swap_cells(p, z, t);
            diff = (int)dist[nx] - (int)dist[r];
            if (diff != 1 && diff != -1)
                bad++;
        }
    }
    fprintf(stderr, "방문 %d, 최장 거리 %d, 검사 오류 %d\n", visited, maxd, bad);
    fprintf(stderr, "dist %zu + queue %zu = %zu바이트, 큐 최대 사용 %u칸 / %d칸\n",
            sizeof(dist), sizeof(queue_), sizeof(dist) + sizeof(queue_),
            (unsigned)peak, QCAP);

    /* 4. 가장 먼 배치에서 목표까지 거리가 1씩 줄어드는 쪽으로 간다 */
    unrank_board(far, p);
    fprintf(stderr, "가장 먼 배치:");
    for (int i = 0; i < 9; i++)
        fprintf(stderr, "%s%d", i && i % 3 == 0 ? " / " : " ", p[i]);
    fprintf(stderr, "\n움직일 조각:");
    for (int cur = far; dist[cur] > 0;) {
        int z = find_blank(p), moved = 0;
        for (int d = 0; d < 4 && !moved; d++) {
            int t = target(z, d), nx;
            if (t < 0)
                continue;
            swap_cells(p, z, t);
            nx = rank_board(p);
            if (dist[nx] + 1 == dist[cur]) {
                fprintf(stderr, " %d", p[z]);
                cur = nx;
                moved = 1;
            } else {
                swap_cells(p, z, t);
            }
        }
        if (!moved)
            return 1;
    }
    fprintf(stderr, "\n");
    return bad ? 1 : 0;
}
