/* N-Queen 해의 개수: 비트마스크 + 좌우 대칭 + 스레드
 *
 * 컴파일: gcc -O2 -std=gnu11 -pthread -o queens queens.c
 * 실행:   ./queens N                     '해의수 방문수' 한 줄 출력
 *         ./queens N 스레드수            스레드 수 지정, 가운데 열 정보는 표준 오류로
 *         ./queens N 스레드수 base       대칭을 쓰지 않는 기준 탐색
 *
 * 방문 수: 빈 판(첫 상태)부터 N개를 다 놓은 상태까지 실제로 만든 상태를 한 번씩 센다.
 * 대칭으로 생략한 가지는 해의 수에만 2배로 반영하고 방문 수에는 넣지 않는다.
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_N 24
#define MAX_TASKS (MAX_N * MAX_N)
#define MAX_THREADS 64

typedef struct {
    uint64_t sol;
    uint64_t visit;
} Count;

/* 두 행까지 놓은 상태 하나가 일감 하나 */
typedef struct {
    uint32_t cols, dl, dr;
    int weight; /* 1: 그대로 셈, 2: 좌우로 뒤집은 해까지 셈 */
} Task;

typedef struct {
    Count by_weight[3]; /* 1번과 2번 칸만 사용 */
} Result;

static int n;
static uint32_t full;
static Task tasks[MAX_TASKS];
static int task_count;
static int next_task;

/* avail: 이번 행에 놓을 수 있는 칸(0이 아님), left: 남은 행 수 */
static void search(Count *c, uint32_t cols, uint32_t dl, uint32_t dr,
                   uint32_t avail, int left)
{
    if (left == 1) { /* 빈 열이 하나뿐이므로 놓을 칸도 정확히 하나 */
        c->visit++;
        c->sol++;
        return;
    }
    while (avail) {
        uint32_t bit = avail & -avail;
        avail ^= bit;
        c->visit++;

        uint32_t nc = cols | bit;
        uint32_t nl = ((dl | bit) << 1) & full;
        uint32_t nr = (dr | bit) >> 1;
        uint32_t na = full & ~(nc | nl | nr);
        if (na)
            search(c, nc, nl, nr, na, left - 1);
    }
}

static void *worker(void *arg)
{
    Result local;
    memset(&local, 0, sizeof local);

    for (;;) {
        int id = __atomic_fetch_add(&next_task, 1, __ATOMIC_RELAXED);
        if (id >= task_count)
            break;
        const Task *t = &tasks[id];
        uint32_t avail = full & ~(t->cols | t->dl | t->dr);
        if (avail)
            search(&local.by_weight[t->weight], t->cols, t->dl, t->dr, avail, n - 2);
    }
    *(Result *)arg = local;
    return NULL;
}

/* 첫 행 col에 놓은 상태를 세고, 둘째 행까지 놓은 상태를 일감으로 만든다 */
static void add_first_column(Result *shared, int col, int weight)
{
    Count *c = &shared->by_weight[weight];
    uint32_t bit = 1u << col;

    c->visit++;
    if (n == 1) {
        c->sol++;
        return;
    }
    uint32_t dl = (bit << 1) & full, dr = bit >> 1;
    uint32_t avail = full & ~(bit | dl | dr);
    while (avail) {
        uint32_t b2 = avail & -avail;
        avail ^= b2;
        c->visit++;
        /* n == 2에서는 둘째 행에 놓을 칸이 없으므로 여기까지 오지 않는다 */
        tasks[task_count++] = (Task){bit | b2, ((dl | b2) << 1) & full,
                                     (dr | b2) >> 1, weight};
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || (n = atoi(argv[1])) < 1 || n > MAX_N) {
        fprintf(stderr, "사용법: %s N(1~%d) [스레드수] [base]\n", argv[0], MAX_N);
        return 1;
    }
    long threads = argc > 2 ? atol(argv[2]) : sysconf(_SC_NPROCESSORS_ONLN);
    if (threads < 1)
        threads = 1;
    if (threads > MAX_THREADS)
        threads = MAX_THREADS;
    int base = argc > 3 && strcmp(argv[3], "base") == 0;

    full = (1u << n) - 1;

    Result total;
    memset(&total, 0, sizeof total);
    if (base) {
        for (int col = 0; col < n; col++)
            add_first_column(&total, col, 1);
    } else {
        for (int col = 0; col < n / 2; col++)
            add_first_column(&total, col, 2);
        if (n % 2 == 1) /* 가운데 열은 뒤집어도 가운데 열이므로 한 번만 센다 */
            add_first_column(&total, n / 2, 1);
    }

    pthread_t tid[MAX_THREADS];
    Result res[MAX_THREADS];
    int made = 0;
    while (made < threads - 1 &&
           pthread_create(&tid[made], NULL, worker, &res[made]) == 0)
        made++;
    worker(&res[made]); /* 주 스레드도 함께 일한다 */
    for (int i = 0; i < made; i++)
        pthread_join(tid[i], NULL);

    for (int i = 0; i <= made; i++) {
        for (int w = 1; w <= 2; w++) {
            total.by_weight[w].sol += res[i].by_weight[w].sol;
            total.by_weight[w].visit += res[i].by_weight[w].visit;
        }
    }

    uint64_t sol = total.by_weight[1].sol + 2 * total.by_weight[2].sol;
    uint64_t visit = 1 + total.by_weight[1].visit + total.by_weight[2].visit; /* 1: 빈 판 */
    printf("%llu %llu\n", (unsigned long long)sol, (unsigned long long)visit);

    if (argc > 2 && !base && n % 2 == 1)
        fprintf(stderr, "가운데 열: 해 %llu, 방문 %llu (스레드 %d개)\n",
                (unsigned long long)total.by_weight[1].sol,
                (unsigned long long)total.by_weight[1].visit, made + 1);
    return 0;
}
