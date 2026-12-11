/*
 * 문제 15: N-Queen 해 개수 빨리 세기
 *
 * 기준: 열, 두 대각선 사용 여부를 정수 비트로 기록하고
 *       놓을 수 있는 칸을 ~(열 | 대각선1 | 대각선2) 한 번으로 구하는 백트래킹
 * 개선 1(대칭): 판을 좌우로 뒤집으면 해가 해로 바뀌므로, 첫 행의 퀸을 왼쪽 절반에만
 *       놓고 개수를 2배 합니다. N이 홀수면 가운데 열은 뒤집어도 자기 자신이라 1배만 더합니다.
 * 개선 2(스레드): 첫 두 행의 놓는 방법마다 일거리 하나를 만들고,
 *       여러 스레드가 일거리를 하나씩 가져가 셉니다(서로 겹치지 않음).
 *
 * 사용법: ./queens_speed 스레드수 [가장큰N]
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

/* 기준 코드 */
static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    if (row == n) return 1;
    long long total = 0;
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;   /* 놓을 수 있는 칸 */
    while (avail) {
        unsigned bit = avail & -avail;                      /* 가장 오른쪽 칸 하나 */
        avail -= bit;
        total += count_from(row + 1, cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1);
    }
    return total;
}

static long long baseline(void) { return count_from(0, 0, 0, 0); }

/* 일거리: 첫 두 행을 놓은 상태와 곱할 수(대칭이면 2, 가운데 열이면 1) */
typedef struct {
    unsigned cols, diag1, diag2;
    int weight;
    long long result;
} Job;

static Job jobs[4096];
static int job_count, next_job;
static pthread_mutex_t job_lock = PTHREAD_MUTEX_INITIALIZER;

static void *worker(void *arg)
{
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&job_lock);
        int j = next_job++;
        pthread_mutex_unlock(&job_lock);
        if (j >= job_count) return NULL;
        jobs[j].result = count_from(2, jobs[j].cols, jobs[j].diag1, jobs[j].diag2) * jobs[j].weight;
    }
}

/* middle_bug가 1이면 "가운데 열도 2배"라는 흔한 실수를 일부러 넣습니다. */
static long long symmetric(int threads, int middle_bug)
{
    if (n == 1) return 1;
    job_count = 0;
    next_job = 0;
    for (int c0 = 0; c0 < (n + 1) / 2; c0++) {
        int is_middle = (n % 2 == 1 && c0 == n / 2);
        int weight = (is_middle && !middle_bug) ? 1 : 2;
        unsigned b0 = 1u << c0;
        unsigned avail = ~(b0 | (b0 << 1) | (b0 >> 1)) & all_cols;
        while (avail) {
            unsigned b1 = avail & -avail;
            avail -= b1;
            jobs[job_count].cols = b0 | b1;
            jobs[job_count].diag1 = ((b0 << 1) | b1) << 1;
            jobs[job_count].diag2 = ((b0 >> 1) | b1) >> 1;
            jobs[job_count].weight = weight;
            job_count++;
        }
    }
    pthread_t th[64];
    for (int i = 0; i < threads; i++) pthread_create(&th[i], NULL, worker, NULL);
    for (int i = 0; i < threads; i++) pthread_join(th[i], NULL);
    long long total = 0;
    for (int j = 0; j < job_count; j++) total += jobs[j].result;
    return total;
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    int threads = argc > 1 ? atoi(argv[1]) : 4;
    int max_n = argc > 2 ? atoi(argv[2]) : 17;

    printf("[N = 1 ~ 12 대조]\n");
    int mismatch = 0, bug_mismatch = 0;
    for (n = 1; n <= 12; n++) {
        all_cols = (1u << n) - 1;
        long long base = baseline();
        if (symmetric(1, 0) != base || symmetric(threads, 0) != base) mismatch++;
        if (symmetric(threads, 1) != base) bug_mismatch++;
    }
    printf("  대칭(1스레드, %d스레드)과 기준이 다른 N: %d개\n", threads, mismatch);
    printf("  '가운데 열도 2배' 실수를 넣으면 다른 N: %d개\n\n", bug_mismatch);

    printf("[시간] N, 기준, 대칭(1스레드), 대칭 + %d스레드\n", threads);
    for (n = 14; n <= max_n; n++) {
        all_cols = (1u << n) - 1;
        double t = now();
        long long base = baseline();
        double t_base = now() - t;
        t = now();
        long long sym = symmetric(1, 0);
        double t_sym = now() - t;
        t = now();
        long long par = symmetric(threads, 0);
        double t_par = now() - t;
        printf("  N=%d: 해 %lld | 기준 %.2f초 | 대칭 %.2f초(%.2f배) | 대칭+스레드 %.2f초(%.2f배) %s\n",
               n, base, t_base, t_sym, t_base / t_sym, t_par, t_base / t_par,
               (sym == base && par == base) ? "" : "개수 불일치!");
    }
    return 0;
}
