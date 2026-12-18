/* N-Queen 해의 개수: 비트마스크 + 첫 행 좌우 대칭 + 스레드
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N [스레드 수] [모드]
 *   모드 생략  대칭 적용, '해의수 방문수' 출력
 *   base       대칭 없이 첫 행의 모든 열을 탐색 (기준 코드)
 *   center     대칭 적용 + 가운데 열의 해와 방문 수를 표준 오류에 출력
 *   bug        가운데 열까지 2배로 세는 실수를 일부러 넣음 */
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_THREADS 64
#define MAX_TASKS 32768

typedef struct {
    uint32_t cols, ld, rd;
    int weight; /* 해를 몇 배로 셀지 */
    int center; /* 첫 행이 가운데 열인 가지인지 */
} Task;

typedef struct {
    uint64_t sol, visits;               /* 전체 */
    uint64_t center_sol, center_visits; /* 가운데 열 가지만 */
} Result;

static uint32_t full;
static int split_depth;
static Task tasks[MAX_TASKS];
static int task_count;
static int next_task;
static Result common; /* 나누기 전의 공통 상태 */

/* 들어온 상태를 한 번 세고 아래를 모두 탐색한다 */
static void search(uint32_t cols, uint32_t ld, uint32_t rd,
                   uint64_t *sol, uint64_t *visits)
{
    ++*visits;
    if (cols == full) {
        ++*sol;
        return;
    }
    uint32_t avail = full & ~(cols | ld | rd);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        search(cols | bit, (ld | bit) << 1, (rd | bit) >> 1, sol, visits);
    }
}

/* split_depth행까지 놓은 상태를 작업으로 모은다. 그보다 얕은 상태는 여기서 센다 */
static void make_tasks(int depth, uint32_t cols, uint32_t ld, uint32_t rd,
                       int weight, int center)
{
    if (depth == split_depth) {
        if (task_count == MAX_TASKS) {
            fprintf(stderr, "작업이 너무 많습니다\n");
            exit(1);
        }
        tasks[task_count++] = (Task){cols, ld, rd, weight, center};
        return;
    }
    common.visits++;
    if (center)
        common.center_visits++;
    uint32_t avail = full & ~(cols | ld | rd);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        make_tasks(depth + 1, cols | bit, (ld | bit) << 1, (rd | bit) >> 1,
                   weight, center);
    }
}

static void *worker(void *arg)
{
    Result r = {0, 0, 0, 0};
    for (;;) {
        int i = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (i >= task_count)
            break;
        const Task *t = &tasks[i];
        uint64_t sol = 0, visits = 0;
        search(t->cols, t->ld, t->rd, &sol, &visits);
        r.sol += sol * (uint64_t)t->weight;
        r.visits += visits; /* 방문 수에는 배수를 곱하지 않는다 */
        if (t->center) {
            r.center_sol += sol;
            r.center_visits += visits;
        }
    }
    *(Result *)arg = r;
    return NULL;
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 0;
    if (n < 1 || n > 20) {
        fprintf(stderr, "사용법: %s N(1~20) [스레드 수] [base|center|bug]\n", argv[0]);
        return 1;
    }
    int threads = argc > 2 ? atoi(argv[2]) : 0;
    if (threads < 1)
        threads = (int)sysconf(_SC_NPROCESSORS_ONLN);
    if (threads < 1)
        threads = 1;
    if (threads > MAX_THREADS)
        threads = MAX_THREADS;
    const char *mode = argc > 3 ? argv[3] : "";
    int base = strcmp(mode, "base") == 0;
    int bug = strcmp(mode, "bug") == 0;

    full = (1u << n) - 1;
    split_depth = n >= 6 ? 3 : 1;

    common.visits = 1; /* 아무것도 놓지 않은 첫 상태 */
    int half = n / 2;
    for (int c = 0; c < n; c++) {
        uint32_t bit = 1u << c;
        int center = (n % 2 == 1 && c == half);
        if (!base && c >= half && !center)
            break; /* 오른쪽 절반은 왼쪽의 거울상 */
        int weight = base ? 1 : center ? (bug ? 2 : 1) : 2;
        make_tasks(1, bit, bit << 1, bit >> 1, weight, center);
    }

    pthread_t tid[MAX_THREADS];
    Result res[MAX_THREADS];
    int started = 0;
    for (int i = 1; i < threads; i++) {
        if (pthread_create(&tid[i], NULL, worker, &res[i]) != 0)
            break;
        started = i;
    }
    worker(&res[0]); /* 주 스레드도 함께 일한다 */

    Result total = common;
    for (int i = 0; i <= started; i++) {
        if (i > 0)
            pthread_join(tid[i], NULL);
        total.sol += res[i].sol;
        total.visits += res[i].visits;
        total.center_sol += res[i].center_sol;
        total.center_visits += res[i].center_visits;
    }

    printf("%" PRIu64 " %" PRIu64 "\n", total.sol, total.visits);
    if (strcmp(mode, "center") == 0)
        fprintf(stderr, "가운데 열: 해 %" PRIu64 ", 방문 %" PRIu64 "\n",
                total.center_sol, total.center_visits);
    return 0;
}
