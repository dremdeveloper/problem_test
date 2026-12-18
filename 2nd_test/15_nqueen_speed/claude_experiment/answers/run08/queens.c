/* N-Queen 해의 수와 방문한 상태 수 (비트마스크 + 좌우 대칭 + 스레드)
   컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
   실행:   ./queens N [스레드 수] [base|mid]
     base: 대칭을 쓰지 않는 기준 탐색(같은 재귀 사용)
     mid : 첫 행 가운데 열의 방문 수와 해의 수를 표준 오류로 따로 출력 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAXN 31
#define MAXT 64

typedef struct {
    uint32_t cols, left, right; /* 둘째 행까지 놓은 상태 */
    int weight;                 /* 해를 몇 배로 셀지: 2 또는 1 */
    int middle;                 /* 첫 행이 가운데 열인가 */
} Task;

typedef struct {
    uint64_t sol, vis, mid_sol, mid_vis;
} Result;

static uint32_t full;
static Task tasks[MAXN * MAXN];
static int ntasks;
static int next_task;

/* avail의 칸마다 퀸을 놓는다. 새로 만든 상태를 한 번씩 방문으로 센다. */
static void search(uint32_t cols, uint32_t left, uint32_t right,
                   uint32_t avail, uint64_t *sol, uint64_t *vis)
{
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        ++*vis;
        uint32_t c = cols | bit;
        if (c == full) {
            ++*sol;
            continue;
        }
        uint32_t l = (left | bit) << 1;
        uint32_t r = (right | bit) >> 1;
        uint32_t a = full & ~(c | l | r);
        if (a)
            search(c, l, r, a, sol, vis);
    }
}

static void *worker(void *arg)
{
    Result res = {0, 0, 0, 0};
    for (;;) {
        int i = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (i >= ntasks)
            break;
        const Task *t = &tasks[i];
        uint64_t sol = 0, vis = 1; /* 둘째 행 상태 자신 */
        if (t->cols == full)
            sol = 1;
        else
            search(t->cols, t->left, t->right,
                   full & ~(t->cols | t->left | t->right), &sol, &vis);
        res.sol += sol * (uint64_t)t->weight;
        res.vis += vis;
        if (t->middle) {
            res.mid_sol += sol;
            res.mid_vis += vis;
        }
    }
    *(Result *)arg = res;
    return NULL;
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 0;
    if (n < 1 || n > MAXN) {
        fprintf(stderr, "usage: %s N(1~%d) [threads] [base|mid]\n",
                argv[0], MAXN);
        return 1;
    }
    long nt = argc > 2 ? atol(argv[2]) : sysconf(_SC_NPROCESSORS_ONLN);
    if (nt < 1)
        nt = 1;
    if (nt > MAXT)
        nt = MAXT;
    int base = argc > 3 && strcmp(argv[3], "base") == 0;
    int show_mid = argc > 3 && strcmp(argv[3], "mid") == 0;

    full = (1u << n) - 1;

    /* 공통 상태(빈 판, 첫 행 상태)는 여기서 한 번만 센다. */
    Result total = {0, 1, 0, 0};
    int limit = base ? n : (n + 1) / 2;
    for (int col = 0; col < limit; col++) {
        int middle = (n % 2 == 1) && col == n / 2;
        int weight = (base || middle) ? 1 : 2; /* 가운데 열은 짝이 없다 */
        uint32_t bit = 1u << col;

        total.vis++;
        if (middle)
            total.mid_vis++;
        if (bit == full) { /* N = 1 */
            total.sol += (uint64_t)weight;
            if (middle)
                total.mid_sol++;
            continue;
        }
        uint32_t left = bit << 1, right = bit >> 1;
        uint32_t avail = full & ~(bit | left | right);
        while (avail) {
            uint32_t b = avail & -avail;
            avail ^= b;
            tasks[ntasks++] = (Task){bit | b, (left | b) << 1,
                                     (right | b) >> 1, weight, middle};
        }
    }

    pthread_t th[MAXT];
    Result res[MAXT];
    int made = 0;
    for (int i = 1; i < nt; i++) {
        if (pthread_create(&th[made], NULL, worker, &res[made]) != 0)
            break;
        made++;
    }
    Result mine;
    worker(&mine); /* 주 스레드도 일한다 */

    total.sol += mine.sol;
    total.vis += mine.vis;
    total.mid_sol += mine.mid_sol;
    total.mid_vis += mine.mid_vis;
    for (int i = 0; i < made; i++) {
        pthread_join(th[i], NULL);
        total.sol += res[i].sol;
        total.vis += res[i].vis;
        total.mid_sol += res[i].mid_sol;
        total.mid_vis += res[i].mid_vis;
    }

    printf("%llu %llu\n", (unsigned long long)total.sol,
           (unsigned long long)total.vis);
    if (show_mid)
        fprintf(stderr, "middle: solutions=%llu visits=%llu\n",
                (unsigned long long)total.mid_sol,
                (unsigned long long)total.mid_vis);
    return 0;
}
