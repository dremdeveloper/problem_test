/* 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N [스레드 수] [sym | base | bug]
 *   sym  : 좌우 대칭 사용(기본값)
 *   base : 대칭 없이 첫 행의 모든 열을 탐색
 *   bug  : 가운데 열까지 2배로 세는 실수를 일부러 넣음
 * 표준 출력: '해의수 방문수'. 모드를 적어 실행하고 N이 홀수이면
 * 가운데 열의 해의 수와 방문 수를 표준 오류로 함께 출력한다.
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SPLIT 3          /* 앞의 세 행까지 놓은 상태를 작업 하나로 나눈다 */
#define MAXN 24
#define MAXTASK (MAXN * MAXN * MAXN)
#define MAXTHREAD 64

typedef struct {
    uint32_t cols, left, right;
    int weight;          /* 해를 몇 배로 셀지 */
    int mid;             /* 첫 행이 가운데 열인지 */
} Task;

typedef struct {
    uint64_t sol, vis;       /* 전체 */
    uint64_t mid_sol, mid_vis; /* 첫 행이 가운데 열인 가지만 */
} Result;

static uint32_t full;
static Task tasks[MAXTASK];
static int ntask;
static int next_task;

/* avail은 이번 행에 놓을 수 있는 칸이며 0이 아니다.
 * 자식 상태는 만들 때 한 번씩 센다. */
static uint64_t rec(uint32_t cols, uint32_t left, uint32_t right,
                    uint32_t avail, uint64_t *vis)
{
    uint64_t sol = 0, v = 0;
    while (avail) {
        uint32_t bit = avail & (0u - avail);
        avail ^= bit;
        v++;
        uint32_t nc = cols | bit;
        uint32_t nl = (left | bit) << 1;
        uint32_t nr = (right | bit) >> 1;
        uint32_t na = full & ~(nc | nl | nr);
        if (na)
            sol += rec(nc, nl, nr, na, vis);
        else if (nc == full)
            sol++;
    }
    *vis += v;
    return sol;
}

static void add_result(Result *r, uint64_t sol, uint64_t vis, int weight, int mid)
{
    r->sol += sol * (uint64_t)weight;
    r->vis += vis;
    if (mid) {
        r->mid_sol += sol;
        r->mid_vis += vis;
    }
}

/* 작업을 나누기 전의 공통 상태는 여기서 한 번만 센다 */
static void make_tasks(int depth, uint32_t cols, uint32_t left, uint32_t right,
                       int weight, int mid, Result *r)
{
    if (depth == SPLIT) {
        tasks[ntask++] = (Task){cols, left, right, weight, mid};
        return;
    }
    add_result(r, cols == full, 1, weight, mid);
    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t bit = avail & (0u - avail);
        avail ^= bit;
        make_tasks(depth + 1, cols | bit, (left | bit) << 1, (right | bit) >> 1,
                   weight, mid, r);
    }
}

static void *worker(void *arg)
{
    Result local = {0, 0, 0, 0};
    for (;;) {
        int i = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (i >= ntask)
            break;
        Task t = tasks[i];
        uint64_t vis = 1, sol = 0;     /* 작업의 첫 상태 */
        uint32_t avail = full & ~(t.cols | t.left | t.right);
        if (avail)
            sol = rec(t.cols, t.left, t.right, avail, &vis);
        else if (t.cols == full)
            sol = 1;
        add_result(&local, sol, vis, t.weight, t.mid);
    }
    *(Result *)arg = local;
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s N [threads] [sym|base|bug]\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    if (n < 1 || n > MAXN) {
        fprintf(stderr, "N must be 1..%d\n", MAXN);
        return 1;
    }
    long nth = argc >= 3 ? atol(argv[2]) : sysconf(_SC_NPROCESSORS_ONLN);
    if (nth < 1)
        nth = 1;
    if (nth > MAXTHREAD)
        nth = MAXTHREAD;
    const char *mode = argc >= 4 ? argv[3] : "sym";
    int base = strcmp(mode, "base") == 0;
    int bug = strcmp(mode, "bug") == 0;

    full = (1u << n) - 1;

    Result total = {0, 1, 0, 0};       /* 빈 판 하나 */
    int last = base ? n : (n + 1) / 2;
    for (int c = 0; c < last; c++) {
        int mid = (n % 2 == 1) && c == n / 2;
        int weight = 2;
        if (base || (mid && !bug))
            weight = 1;
        uint32_t bit = 1u << c;
        make_tasks(1, bit, bit << 1, bit >> 1, weight, mid, &total);
    }

    pthread_t th[MAXTHREAD];
    Result part[MAXTHREAD];
    int made = 0;
    memset(part, 0, sizeof part);
    /* 주 스레드도 일하므로 nth - 1개만 새로 만든다 */
    for (int i = 1; i < nth; i++) {
        if (pthread_create(&th[made], NULL, worker, &part[made + 1]) != 0)
            break;
        made++;
    }
    worker(&part[0]);
    for (int i = 0; i < made; i++)
        pthread_join(th[i], NULL);

    for (int i = 0; i <= made; i++) {
        total.sol += part[i].sol;
        total.vis += part[i].vis;
        total.mid_sol += part[i].mid_sol;
        total.mid_vis += part[i].mid_vis;
    }

    printf("%llu %llu\n", (unsigned long long)total.sol,
           (unsigned long long)total.vis);
    if (argc >= 4 && n % 2 == 1)
        fprintf(stderr, "middle column: %llu %llu\n",
                (unsigned long long)total.mid_sol,
                (unsigned long long)total.mid_vis);
    return 0;
}
