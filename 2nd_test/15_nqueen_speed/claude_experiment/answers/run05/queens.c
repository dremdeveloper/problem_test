/* N-Queen 해의 개수: 비트마스크 + 첫 행 좌우 대칭 + 스레드
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N [스레드 수] [v]
 * 출력:   해의수 방문수  (v를 주면 가운데 열의 통계를 표준 오류에 출력) */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define SPLIT_ROW 2        /* 두 행까지 놓은 상태를 일감 하나로 삼는다 */
#define MAX_TASKS 1024
#define MAX_THREADS 64

typedef struct {
    uint32_t cols, left, right;
    int weight;            /* 해에 곱할 값: 대칭 가지는 2, 가운데 열은 1 */
} Task;

typedef struct {
    uint64_t solutions, visits;
    uint64_t mid_solutions, mid_visits;
} Result;

static uint32_t full;
static Task tasks[MAX_TASKS];
static int task_count;
static atomic_int next_task;

/* 현재 상태의 방문은 호출한 쪽에서 이미 셌다. avail은 놓을 수 있는 칸이다. */
static void dfs(uint32_t cols, uint32_t left, uint32_t right, uint32_t avail,
                uint64_t *sol, uint64_t *vis) {
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        uint32_t c = cols | bit;
        ++*vis;
        if (c == full) {
            ++*sol;
            continue;
        }
        uint32_t l = (left | bit) << 1;
        uint32_t r = (right | bit) >> 1;
        uint32_t a = full & ~(c | l | r);
        if (a) dfs(c, l, r, a, sol, vis);
    }
}

static void *worker(void *arg) {
    Result local = {0, 0, 0, 0};
    for (;;) {
        int id = atomic_fetch_add(&next_task, 1);
        if (id >= task_count) break;
        const Task *t = &tasks[id];
        uint64_t sol = 0, vis = 1;     /* 일감의 시작 상태 */
        if (t->cols == full)
            sol = 1;
        else
            dfs(t->cols, t->left, t->right,
                full & ~(t->cols | t->left | t->right), &sol, &vis);
        local.solutions += sol * (uint64_t)t->weight;
        local.visits += vis;
        if (t->weight == 1) {
            local.mid_solutions += sol;
            local.mid_visits += vis;
        }
    }
    *(Result *)arg = local;
    return NULL;
}

/* 나누기 전의 공통 상태를 한 번씩 세면서 일감을 만든다 */
static void split(int row, uint32_t cols, uint32_t left, uint32_t right,
                  int weight, Result *common) {
    if (row == SPLIT_ROW || cols == full) {
        if (task_count >= MAX_TASKS) exit(1);
        tasks[task_count++] = (Task){cols, left, right, weight};
        return;
    }
    common->visits++;
    if (weight == 1) common->mid_visits++;
    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        split(row + 1, cols | bit, (left | bit) << 1, (right | bit) >> 1,
              weight, common);
    }
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 0;
    if (n < 1 || n > 20) {
        fprintf(stderr, "사용법: %s N(1~20) [스레드 수] [v]\n", argv[0]);
        return 1;
    }
    long threads = argc > 2 ? atol(argv[2]) : 0;
    if (threads < 1) {
        threads = sysconf(_SC_NPROCESSORS_ONLN);
        if (threads > 4) threads = 4;
    }
    if (threads < 1) threads = 1;
    if (threads > MAX_THREADS) threads = MAX_THREADS;

    full = (1u << n) - 1;
    Result total = {0, 1, 0, 0};       /* 빈 판 */
    for (int col = 0; col < n / 2; col++) {
        uint32_t bit = 1u << col;
        split(1, bit, bit << 1, bit >> 1, 2, &total);
    }
    if (n % 2 == 1) {                  /* 가운데 열은 자기 자신과 대칭이다 */
        uint32_t bit = 1u << (n / 2);
        split(1, bit, bit << 1, bit >> 1, 1, &total);
    }

    pthread_t tid[MAX_THREADS];
    int started[MAX_THREADS] = {0};
    Result res[MAX_THREADS] = {{0, 0, 0, 0}};
    for (int i = 1; i < threads; i++)
        started[i] = pthread_create(&tid[i], NULL, worker, &res[i]) == 0;
    worker(&res[0]);                   /* 메인 스레드도 함께 일한다 */
    for (int i = 1; i < threads; i++)
        if (started[i]) pthread_join(tid[i], NULL);

    for (int i = 0; i < threads; i++) {
        total.solutions += res[i].solutions;
        total.visits += res[i].visits;
        total.mid_solutions += res[i].mid_solutions;
        total.mid_visits += res[i].mid_visits;
    }
    printf("%llu %llu\n", (unsigned long long)total.solutions,
           (unsigned long long)total.visits);
    if (argc > 3 && n % 2 == 1)
        fprintf(stderr, "가운데 열: 해 %llu, 방문 %llu\n",
                (unsigned long long)total.mid_solutions,
                (unsigned long long)total.mid_visits);
    return 0;
}
