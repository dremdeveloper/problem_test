/* N-Queen 해의 개수: 비트마스크 + 첫 행 좌우 대칭 + 스레드
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 사용:   ./queens N [스레드 수] [sym|base|bug]
 *   sym   대칭 적용(기본값)
 *   base  대칭 없이 첫 행의 모든 열 탐색
 *   bug   가운데 열까지 2배로 세는 일부러 넣은 실수
 * 표준 출력은 '해의수 방문수' 한 줄이다. 스레드 수를 적으면 가운데 열의
 * 방문 수와 해의 수를 표준 오류로 함께 낸다.
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef unsigned long long u64;

#define MAX_THREADS 64
#define SPLIT_DEPTH 3           /* 이 행까지 놓은 상태를 일감으로 나눈다 */

typedef struct {
    uint32_t cols, ld, rd;      /* 열, 왼쪽 아래 대각선, 오른쪽 아래 대각선 */
    int weight;                 /* 해 하나를 몇 개로 셀지 */
    int center;                 /* 첫 퀸이 가운데 열인가 */
} Task;

typedef struct { u64 sols, visits; } Count;
typedef struct { u64 sols, visits, center_sols, center_visits; } Result;

static uint32_t full;
static Task *tasks;
static int ntasks, next_task;

/* avail은 비어 있지 않다. 자식 상태를 만들 때마다 한 번씩 센다. */
static void dfs(Count *c, uint32_t cols, uint32_t ld, uint32_t rd, uint32_t avail)
{
    do {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        uint32_t nc = cols | bit, nl = (ld | bit) << 1, nr = (rd | bit) >> 1;
        uint32_t na = full & ~(nc | nl | nr);
        c->visits++;
        if (na) dfs(c, nc, nl, nr, na);
        else if (nc == full) c->sols++;
    } while (avail);
}

static void *worker(void *arg)
{
    Result r = {0, 0, 0, 0};
    for (;;) {
        int k = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (k >= ntasks) break;
        const Task *t = &tasks[k];
        Count c = {0, 1};       /* 일감으로 넘어온 상태 자신 */
        uint32_t avail = full & ~(t->cols | t->ld | t->rd);
        if (avail) dfs(&c, t->cols, t->ld, t->rd, avail);
        else if (t->cols == full) c.sols = 1;
        r.sols += c.sols * (u64)t->weight;
        r.visits += c.visits;
        if (t->center) {
            r.center_sols += c.sols;
            r.center_visits += c.visits;
        }
    }
    *(Result *)arg = r;
    return NULL;
}

static int usable_cpus(void)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    if (sched_getaffinity(0, sizeof set, &set) == 0) return CPU_COUNT(&set);
    long k = sysconf(_SC_NPROCESSORS_ONLN);
    return k > 0 ? (int)k : 1;
}

int main(int argc, char **argv)
{
    int n = argc >= 2 ? atoi(argv[1]) : 0;
    int nt = argc >= 3 ? atoi(argv[2]) : usable_cpus();
    const char *mode = argc >= 4 ? argv[3] : "sym";
    int base = strcmp(mode, "base") == 0, bug = strcmp(mode, "bug") == 0;

    if (n < 1 || n > 24 || (!base && !bug && strcmp(mode, "sym") != 0)) {
        fprintf(stderr, "사용법: %s N(1~24) [스레드 수] [sym|base|bug]\n", argv[0]);
        return 1;
    }
    if (nt < 1) nt = 1;
    if (nt > MAX_THREADS) nt = MAX_THREADS;
    full = (1u << n) - 1;

    size_t cap = (size_t)n * n * n + 1;
    Task *cur = malloc(cap * sizeof *cur), *nxt = malloc(cap * sizeof *nxt);
    if (!cur || !nxt) return 1;

    Result total = {0, 1, 0, 0};    /* 빈 판 하나 */
    int cnt = 0;
    int last = base ? n : (n + 1) / 2;
    for (int i = 0; i < last; i++) {
        int center = (n % 2 == 1 && i == n / 2);
        uint32_t bit = 1u << i;
        int weight = base ? 1 : (center && !bug) ? 1 : 2;
        cur[cnt++] = (Task){bit, bit << 1, bit >> 1, weight, center};
    }

    /* 나누기 전의 공통 상태는 여기서 한 번만 센다 */
    for (int depth = 1; depth < SPLIT_DEPTH && depth < n; depth++) {
        int m = 0;
        for (int k = 0; k < cnt; k++) {
            Task t = cur[k];
            uint32_t avail = full & ~(t.cols | t.ld | t.rd);
            total.visits++;
            if (t.center) total.center_visits++;
            while (avail) {
                uint32_t bit = avail & -avail;
                avail ^= bit;
                nxt[m++] = (Task){t.cols | bit, (t.ld | bit) << 1, (t.rd | bit) >> 1,
                                  t.weight, t.center};
            }
        }
        Task *tmp = cur; cur = nxt; nxt = tmp;
        cnt = m;
    }
    tasks = cur;
    ntasks = cnt;

    pthread_t th[MAX_THREADS];
    Result res[MAX_THREADS];
    int started = 1;                /* 0번은 지금 이 스레드 */
    while (started < nt && pthread_create(&th[started], NULL, worker, &res[started]) == 0)
        started++;
    worker(&res[0]);
    for (int i = 1; i < started; i++) pthread_join(th[i], NULL);

    for (int i = 0; i < started; i++) {
        total.sols += res[i].sols;
        total.visits += res[i].visits;
        total.center_sols += res[i].center_sols;
        total.center_visits += res[i].center_visits;
    }
    printf("%llu %llu\n", total.sols, total.visits);
    if (argc >= 3)
        fprintf(stderr, "N=%d 방식=%s 스레드=%d 가운데 열 방문=%llu 가운데 열 해=%llu\n",
                n, mode, started, total.center_visits, total.center_sols);
    free(cur);
    free(nxt);
    return 0;
}
