/* N-Queen 해의 수 세기: 비트마스크 + 첫 행 좌우 대칭 + 스레드
 *
 * 컴파일: gcc -O2 -std=gnu11 -pthread queens.c -o queens
 * 실행:   ./queens N [스레드 수] [sym|base|bug]
 *   sym  : 대칭 적용(기본값)
 *   base : 대칭 없이 첫 행의 모든 열을 탐색(기준)
 *   bug  : 가운데 열까지 2배로 세는 실수를 일부러 넣은 것
 * 출력:   해의수 방문수
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 24
#define MAXT 64

typedef struct {
    uint64_t sols, visits;
} Count;

typedef struct {
    uint32_t cols, left, right;
    uint64_t weight; /* 이 가지의 해를 몇 배로 셀지 */
} Task;

static uint32_t full;
static Task tasks[MAXN * MAXN];
static int task_count;
static atomic_int next_task;

/* 호출 한 번이 상태 하나이다. */
static void search(uint32_t cols, uint32_t left, uint32_t right, Count *c) {
    c->visits++;
    if (cols == full) {
        c->sols++;
        return;
    }
    uint32_t avail = full & ~(cols | left | right);
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        search(cols | bit, (left | bit) << 1, (right | bit) >> 1, c);
    }
}

static void *worker(void *arg) {
    Count total = {0, 0};
    for (;;) {
        int i = atomic_fetch_add(&next_task, 1);
        if (i >= task_count) break;
        Count c = {0, 0};
        search(tasks[i].cols, tasks[i].left, tasks[i].right, &c);
        total.sols += c.sols * tasks[i].weight;
        total.visits += c.visits; /* 생략한 가지는 방문 수에 넣지 않는다 */
    }
    *(Count *)arg = total;
    return NULL;
}

static int available_threads(void) {
    cpu_set_t set;
    CPU_ZERO(&set);
    if (sched_getaffinity(0, sizeof set, &set) != 0) return 1;
    int n = CPU_COUNT(&set);
    return n < 1 ? 1 : n;
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 0;
    if (n < 1 || n > MAXN) {
        fprintf(stderr, "사용법: %s N [스레드 수] [sym|base|bug]  (1 <= N <= %d)\n", argv[0], MAXN);
        return 1;
    }
    int threads = argc > 2 ? atoi(argv[2]) : available_threads();
    if (threads < 1) threads = 1;
    if (threads > MAXT) threads = MAXT;
    int base = argc > 3 && strcmp(argv[3], "base") == 0;
    int bug = argc > 3 && strcmp(argv[3], "bug") == 0;

    full = (1u << n) - 1;
    Count total = {0, 1}; /* 아무것도 놓지 않은 첫 상태 */

    /* 첫 행: 왼쪽 절반은 2배, N이 홀수일 때 가운데 열은 1배 */
    int last = base ? n : (n + 1) / 2;
    for (int col = 0; col < last; col++) {
        int center = (n % 2 == 1 && col == n / 2);
        uint64_t weight = base ? 1 : (center && !bug ? 1 : 2);
        uint32_t bit = 1u << col;
        total.visits++; /* 첫 행에 하나 놓은 상태 */
        if (bit == full) { /* N = 1 */
            total.sols += weight;
            continue;
        }
        uint32_t left = bit << 1, right = bit >> 1;
        uint32_t avail = full & ~(bit | left | right);
        while (avail) { /* 둘째 행까지 놓은 상태를 일감 하나로 만든다 */
            uint32_t b = avail & -avail;
            avail ^= b;
            tasks[task_count++] = (Task){bit | b, (left | b) << 1, (right | b) >> 1, weight};
        }
    }

    pthread_t tid[MAXT];
    Count part[MAXT];
    int started = 1; /* 0번 일꾼은 main이 맡는다 */
    while (started < threads) {
        if (pthread_create(&tid[started], NULL, worker, &part[started]) != 0) break;
        started++;
    }
    worker(&part[0]);
    for (int i = 1; i < started; i++) pthread_join(tid[i], NULL);
    for (int i = 0; i < started; i++) {
        total.sols += part[i].sols;
        total.visits += part[i].visits;
    }
    printf("%llu %llu\n", (unsigned long long)total.sols, (unsigned long long)total.visits);
    return 0;
}
