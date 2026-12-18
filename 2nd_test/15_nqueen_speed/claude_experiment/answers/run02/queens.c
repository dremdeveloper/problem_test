/* N-Queen 해의 수와 방문한 상태 수 (비트마스크 + 좌우 대칭 + 스레드)
 *
 * ./queens N        대칭 + 스레드(사용 가능한 수, 최대 4개). '해의수 방문수' 출력
 * ./queens N T      스레드 T개. T = 0이면 대칭도 스레드도 쓰지 않는 기준 코드
 * ./queens N T -v   첫 행 가운데 열 가지의 방문 수와 해의 수를 stderr에 더 출력
 *
 * gcc -O2 -std=gnu11 -pthread -o queens queens.c
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_N 24
#define MAX_THREADS 64
#define MAX_TASKS (MAX_N * MAX_N)

typedef struct {
    uint64_t solutions;
    uint64_t visits;
} Count;

typedef struct {
    uint32_t cols, left, right;
    int center; /* 첫 행이 가운데 열이면 1 */
} Task;

typedef struct {
    Count side, center;
} Result;

static uint32_t full;
static Task tasks[MAX_TASKS];
static int task_count;
static atomic_int next_task;

/* 기준 코드와 대칭 코드가 함께 쓰는 재귀. 들어온 상태를 한 번 센다. */
static void search(uint32_t cols, uint32_t left, uint32_t right, Count *c)
{
    c->visits++;
    if (cols == full) {
        c->solutions++;
        return;
    }
    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        search(cols | bit, (left | bit) << 1, (right | bit) >> 1, c);
    }
}

static void *worker(void *arg)
{
    Result *out = arg;
    Result r = {{0, 0}, {0, 0}};
    for (;;) {
        int i = atomic_fetch_add(&next_task, 1);
        if (i >= task_count)
            break;
        const Task *t = &tasks[i];
        search(t->cols, t->left, t->right, t->center ? &r.center : &r.side);
    }
    *out = r;
    return NULL;
}

/* 첫 행에 col을 놓은 상태를 세고, 둘째 행의 가지를 작업으로 나눈다. */
static void expand_first_row(int col, int center, Count *c)
{
    uint32_t bit = 1u << col;
    uint32_t cols = bit, left = bit << 1, right = bit >> 1;

    c->visits++;
    if (cols == full) { /* N = 1 */
        c->solutions++;
        return;
    }
    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t b = avail & -avail;
        avail ^= b;
        tasks[task_count++] =
            (Task){cols | b, (left | b) << 1, (right | b) >> 1, center};
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s N [threads] [-v]\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    if (n < 1 || n > MAX_N) {
        fprintf(stderr, "N must be 1..%d\n", MAX_N);
        return 1;
    }
    full = (1u << n) - 1;

    int threads;
    if (argc > 2) {
        threads = atoi(argv[2]);
    } else {
        long cpu = sysconf(_SC_NPROCESSORS_ONLN);
        threads = cpu < 1 ? 1 : cpu > 4 ? 4 : (int)cpu;
    }
    if (threads < 0 || threads > MAX_THREADS) {
        fprintf(stderr, "threads must be 0..%d\n", MAX_THREADS);
        return 1;
    }

    if (threads == 0) { /* 기준 코드 */
        Count c = {0, 0};
        search(0, 0, 0, &c);
        printf("%llu %llu\n", (unsigned long long)c.solutions,
               (unsigned long long)c.visits);
        return 0;
    }

    /* 첫 행의 왼쪽 절반만 탐색하고, N이 홀수이면 가운데 열을 따로 탐색한다. */
    Count side = {0, 0}, center = {0, 0};
    for (int col = 0; col < n / 2; col++)
        expand_first_row(col, 0, &side);
    if (n % 2 == 1)
        expand_first_row(n / 2, 1, &center);

    pthread_t tid[MAX_THREADS];
    Result res[MAX_THREADS];
    for (int i = 0; i < threads; i++) {
        if (pthread_create(&tid[i], NULL, worker, &res[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }
    for (int i = 0; i < threads; i++) {
        pthread_join(tid[i], NULL);
        side.solutions += res[i].side.solutions;
        side.visits += res[i].side.visits;
        center.solutions += res[i].center.solutions;
        center.visits += res[i].center.visits;
    }

    /* 해의 수만 2배로 한다. 가운데 열은 1배. 방문 수의 1은 빈 판이다. */
    uint64_t solutions = 2 * side.solutions + center.solutions;
    uint64_t visits = 1 + side.visits + center.visits;
    printf("%llu %llu\n", (unsigned long long)solutions,
           (unsigned long long)visits);

    if (argc > 3 && strcmp(argv[3], "-v") == 0)
        fprintf(stderr, "threads=%d center: visits=%llu solutions=%llu\n",
                threads, (unsigned long long)center.visits,
                (unsigned long long)center.solutions);
    return 0;
}
