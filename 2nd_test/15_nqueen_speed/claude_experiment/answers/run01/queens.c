/*
 * N-Queen 해의 개수: 비트마스크 + 좌우 대칭 + 스레드
 *
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N [스레드수] [base] [detail]
 *   base   대칭을 쓰지 않는 기준 탐색
 *   detail 가운데 열의 해와 방문 수를 표준 오류로 출력
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_N 30
#define MAX_THREADS 64
#define SPLIT_ROW 3             /* 이 행에 도달한 상태를 작업 하나로 삼는다 */

typedef struct {
    uint64_t sol;
    uint64_t vis;
} Count;

typedef struct {
    uint32_t cols, left, right;
    int group;                  /* 0: 일반 열, 1: 가운데 열 */
} Task;

typedef struct {
    Count group[2];
} Result;

static uint32_t full;
static Task *tasks;
static size_t task_count, task_cap;
static atomic_size_t next_task;

static void push_task(uint32_t cols, uint32_t left, uint32_t right, int group)
{
    if (task_count == task_cap) {
        task_cap = task_cap ? task_cap * 2 : 1024;
        Task *grown = realloc(tasks, task_cap * sizeof *tasks);
        if (grown == NULL) {
            perror("realloc");
            exit(1);
        }
        tasks = grown;
    }
    tasks[task_count++] = (Task){cols, left, right, group};
}

/* 상태의 방문은 그 상태를 만든 쪽에서 센다. 그래서 어떤 상태도 두 번 세지 않는다. */
static void solve(uint32_t cols, uint32_t left, uint32_t right, Count *cnt)
{
    uint32_t avail = full & ~(cols | left | right);

    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        cnt->vis++;
        if ((cols | bit) == full)
            cnt->sol++;
        else
            solve(cols | bit, (left | bit) << 1, (right | bit) >> 1, cnt);
    }
}

/* row개의 퀸을 놓은 상태에서 SPLIT_ROW까지 펼쳐 작업 목록을 만든다 */
static void expand(int row, uint32_t cols, uint32_t left, uint32_t right,
                   int group, Count *cnt)
{
    if (cols == full) {
        cnt->sol++;
        return;
    }
    if (row == SPLIT_ROW) {
        push_task(cols, left, right, group);
        return;
    }

    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        cnt->vis++;
        expand(row + 1, cols | bit, (left | bit) << 1, (right | bit) >> 1,
               group, cnt);
    }
}

static void first_row(int col, int group, Result *res)
{
    uint32_t bit = UINT32_C(1) << col;

    res->group[group].vis++;
    expand(1, bit, bit << 1, bit >> 1, group, &res->group[group]);
}

static void *worker(void *arg)
{
    Result *out = arg;
    Result local;

    memset(&local, 0, sizeof local);
    for (;;) {
        size_t i = atomic_fetch_add(&next_task, 1);
        if (i >= task_count)
            break;
        solve(tasks[i].cols, tasks[i].left, tasks[i].right,
              &local.group[tasks[i].group]);
    }
    *out = local;
    return NULL;
}

/* 1, 2, 4 중 사용할 수 있는 가장 큰 스레드 수 */
static int default_threads(void)
{
    long cpu = sysconf(_SC_NPROCESSORS_ONLN);
    return cpu >= 4 ? 4 : cpu >= 2 ? 2 : 1;
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 0;
    int threads = default_threads();
    int base = 0, detail = 0;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "base") == 0)
            base = 1;
        else if (strcmp(argv[i], "detail") == 0)
            detail = 1;
        else
            threads = atoi(argv[i]);
    }
    if (n < 1 || n > MAX_N || threads < 1 || threads > MAX_THREADS) {
        fprintf(stderr, "usage: %s N [threads] [base] [detail]\n", argv[0]);
        return 1;
    }

    full = (UINT32_C(1) << n) - 1;

    Result total;
    memset(&total, 0, sizeof total);

    if (base) {
        for (int c = 0; c < n; c++)
            first_row(c, 0, &total);
    } else {
        for (int c = 0; c < n / 2; c++)
            first_row(c, 0, &total);
        if (n % 2 == 1)
            first_row(n / 2, 1, &total);
    }

    pthread_t tid[MAX_THREADS];
    Result part[MAX_THREADS];
    int created = 0;

    memset(part, 0, sizeof part);
    for (int t = 1; t < threads; t++) {
        if (pthread_create(&tid[created], NULL, worker, &part[created + 1]) != 0)
            break;              /* 못 만들면 만든 스레드만으로 끝낸다 */
        created++;
    }
    worker(&part[0]);
    for (int t = 0; t < created; t++)
        pthread_join(tid[t], NULL);

    for (int t = 0; t <= created; t++)
        for (int g = 0; g < 2; g++) {
            total.group[g].sol += part[t].group[g].sol;
            total.group[g].vis += part[t].group[g].vis;
        }

    /* 왼쪽 절반만 2배, 가운데 열은 1배. 맨 앞의 1은 빈 판 상태 */
    uint64_t sol = total.group[0].sol * (base ? 1 : 2) + total.group[1].sol;
    uint64_t vis = 1 + total.group[0].vis + total.group[1].vis;

    printf("%llu %llu\n", (unsigned long long)sol, (unsigned long long)vis);
    if (detail)
        fprintf(stderr, "threads %d, middle: solutions %llu, visits %llu\n",
                created + 1,
                (unsigned long long)total.group[1].sol,
                (unsigned long long)total.group[1].vis);

    free(tasks);
    return 0;
}
