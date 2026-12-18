/* N-Queen 해의 수와 방문 상태 수 (비트마스크 백트래킹 + 첫 행 좌우 대칭 + pthread)
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N            대칭 + 스레드(사용 가능한 코어 수, 최대 4)
 *         ./queens N T          스레드 T개 (T >= 1)
 *         ./queens N 0          기준 코드: 대칭 없음, 스레드 1개
 *         ./queens N T v        가운데 열 통계와 걸린 시간을 표준 오류로 출력
 * 출력:   '해의수 방문수' 한 줄. 방문수는 빈 판(첫 상태)과 퀸을 다 놓은 상태(끝 상태)를
 *         포함해 실제로 방문한 상태를 한 번씩 센 값이다. 대칭으로 생략한 가지는
 *         해의 수에만 2배로 반영한다.
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    unsigned long long sol, vis;
} Cnt;

typedef struct {
    uint32_t avail, cols, l, r;
    int mid;            /* 1이면 첫 행 가운데 열에서 나온 가지 */
} Task;

static uint32_t FULL;
static Task *tasks;
static int ntasks;
static int next_task;   /* 원자적으로 늘리는 작업 번호 */

/* avail의 각 칸에 퀸을 놓아 본다. 자식 상태를 방문할 때마다 vis를 센다. */
static void rec(uint32_t avail, uint32_t cols, uint32_t l, uint32_t r, Cnt *c)
{
    while (avail) {
        uint32_t bit = avail & (0u - avail);
        avail ^= bit;
        uint32_t nc = cols | bit;
        uint32_t nl = (l | bit) << 1;
        uint32_t nr = (r | bit) >> 1;
        c->vis++;
        if (nc == FULL) {
            c->sol++;
            continue;
        }
        uint32_t na = FULL & ~(nc | nl | nr);
        if (na)
            rec(na, nc, nl, nr, c);
    }
}

typedef struct {
    pthread_t th;
    Cnt c[2];           /* [0]: 왼쪽 절반 가지, [1]: 가운데 열 가지 */
} Worker;

static void *worker(void *arg)
{
    Worker *w = arg;
    for (;;) {
        int i = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (i >= ntasks)
            break;
        Task *t = &tasks[i];
        rec(t->avail, t->cols, t->l, t->r, &w->c[t->mid]);
    }
    return NULL;
}

static int cpu_count(void)
{
    cpu_set_t s;
    if (sched_getaffinity(0, sizeof s, &s) == 0) {
        int k = CPU_COUNT(&s);
        if (k > 0)
            return k;
    }
    long k = sysconf(_SC_NPROCESSORS_ONLN);
    return k > 0 ? (int)k : 1;
}

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s N [threads|0] [v]\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    if (n < 1 || n > 30) {
        fprintf(stderr, "N은 1~30이어야 합니다\n");
        return 1;
    }
    int nth = cpu_count();
    if (nth > 4)
        nth = 4;
    if (argc >= 3)
        nth = atoi(argv[2]);
    int verbose = argc >= 4 && argv[3][0] == 'v';
    FULL = (n == 32) ? 0xFFFFFFFFu : ((1u << n) - 1);
    double t0 = now();

    if (nth <= 0) {                       /* 기준 코드 */
        Cnt c = {0, 1};                   /* 빈 판 1개 */
        rec(FULL, 0, 0, 0, &c);
        printf("%llu %llu\n", c.sol, c.vis);
        if (verbose)
            fprintf(stderr, "baseline time %.3f s\n", now() - t0);
        return 0;
    }

    /* 첫 두 행은 여기서 한 번만 방문해 세고, 세 번째 행부터를 작업으로 나눈다 */
    Cnt common[2] = {{0, 0}, {0, 0}};
    unsigned long long visits = 1;        /* 빈 판 */
    tasks = malloc(sizeof(Task) * (size_t)(n / 2 + 1) * (size_t)n + 1);
    if (!tasks)
        return 1;
    ntasks = 0;
    int ncols = n / 2 + (n & 1);
    for (int c = 0; c < ncols; c++) {
        int mid = (n & 1) && c == n / 2;
        uint32_t bit = 1u << c;
        uint32_t cols = bit, l = bit << 1, r = bit >> 1;
        common[mid].vis++;
        if (cols == FULL) {               /* N = 1 */
            common[mid].sol++;
            continue;
        }
        uint32_t avail = FULL & ~(cols | l | r);
        while (avail) {
            uint32_t b2 = avail & (0u - avail);
            avail ^= b2;
            uint32_t nc = cols | b2, nl = (l | b2) << 1, nr = (r | b2) >> 1;
            common[mid].vis++;
            if (nc == FULL) {
                common[mid].sol++;
                continue;
            }
            uint32_t na = FULL & ~(nc | nl | nr);
            if (na)
                tasks[ntasks++] = (Task){na, nc, nl, nr, mid};
        }
    }

    Worker *w = calloc((size_t)nth, sizeof(Worker));
    if (!w)
        return 1;
    int started = 1;                      /* w[0]은 main 스레드가 맡는다 */
    for (int i = 1; i < nth; i++) {
        if (pthread_create(&w[i].th, NULL, worker, &w[i]) != 0)
            break;
        started++;
    }
    worker(&w[0]);
    for (int i = 1; i < started; i++)
        pthread_join(w[i].th, NULL);

    Cnt tot[2] = {common[0], common[1]};
    for (int i = 0; i < started; i++)
        for (int k = 0; k < 2; k++) {
            tot[k].sol += w[i].c[k].sol;
            tot[k].vis += w[i].c[k].vis;
        }
    unsigned long long sols = 2 * tot[0].sol + tot[1].sol;
    visits += tot[0].vis + tot[1].vis;
    printf("%llu %llu\n", sols, visits);

    if (verbose) {
        if (n & 1)
            fprintf(stderr, "middle column: visits %llu, solutions %llu\n",
                    tot[1].vis, tot[1].sol);
        fprintf(stderr, "threads %d (requested %d, cpus %d), tasks %d, time %.3f s\n",
                started, nth, cpu_count(), ntasks, now() - t0);
    }
    free(w);
    free(tasks);
    return 0;
}
