/*
 * 문제 12: 선형 탐사와 체이닝의 평균 탐사 횟수 측정
 *
 * - 테이블 크기 m(약 10만), 적재율 α = 0.5, 0.7, 0.9, 0.95
 * - 키는 32비트 무작위 정수, 해시는 key % m
 * - "있는 키를 찾는 데 필요한 탐사 횟수"는 그 키를 넣을 때 들여다본 칸 수와 같습니다
 *   (선형 탐사는 지우지 않으면 넣은 자리가 바뀌지 않으므로).
 *   그래서 넣을 때 센 칸 수의 평균을 성공 탐색 평균 탐사 횟수로 씁니다.
 * - 체이닝은 리스트 앞에 붙이지 않고 뒤에 붙여, 키를 찾을 때 비교하는 횟수
 *   (자기 앞에 있던 키 수 + 1)를 셉니다.
 * - 실험을 여러 번 반복해 평균, 가장 작은 값, 가장 큰 값을 냅니다.
 */
#include <stdio.h>
#include <stdlib.h>

static unsigned long long rng_state;
static unsigned int next_random(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (unsigned int)(rng_state >> 32);
}

/* 선형 탐사 한 번: 평균 탐사 횟수를 돌려줍니다. */
static double linear_probing_once(int m, double alpha, char *used)
{
    for (int i = 0; i < m; i++) used[i] = 0;
    int n = (int)(alpha * m);
    long long probes = 0;
    for (int k = 0; k < n; k++) {
        unsigned int key = next_random();
        int h = key % m, p = 1;
        while (used[h]) {           /* 찬 칸이면 다음 칸으로 */
            h = (h + 1 == m) ? 0 : h + 1;
            p++;
        }
        used[h] = 1;
        probes += p;
    }
    return (double)probes / n;
}

/* 체이닝 한 번: 버킷마다 들어 있는 키 수만 알면 됩니다. */
static double chaining_once(int m, double alpha, int *bucket_len)
{
    for (int i = 0; i < m; i++) bucket_len[i] = 0;
    int n = (int)(alpha * m);
    long long compares = 0;
    for (int k = 0; k < n; k++) {
        int h = next_random() % m;
        bucket_len[h]++;
        compares += bucket_len[h];  /* 뒤에 붙인 키는 앞의 키를 다 지나야 찾음 */
    }
    return (double)compares / n;
}

static void repeat(const char *name, int m, double alpha, int runs, int chaining,
                   char *used, int *bucket_len)
{
    double sum = 0, lo = 1e18, hi = 0;
    for (int r = 0; r < runs; r++) {
        rng_state = 0x9E3779B97F4A7C15ULL ^ (unsigned long long)(r + 1) * 1000003ULL
                    ^ (unsigned long long)(alpha * 1000) << 40;
        double v = chaining ? chaining_once(m, alpha, bucket_len)
                            : linear_probing_once(m, alpha, used);
        sum += v;
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    double formula = chaining ? 1 + alpha / 2 : (1 + 1 / (1 - alpha)) / 2;
    printf("  %-8s m=%6d α=%.2f %3d번: 평균 %7.3f (가장 작은 값 %7.3f, 가장 큰 값 %7.3f)  식 %7.3f\n",
           name, m, alpha, runs, sum / runs, lo, hi, formula);
}

int main(void)
{
    const double alphas[] = { 0.5, 0.7, 0.9, 0.95 };
    const int sizes[] = { 100000, 100003 };
    char *used = malloc(100003);
    int *bucket_len = malloc(sizeof(int) * 100003);

    printf("[선형 탐사, 20번 반복]  식: (1 + 1/(1-α)) / 2\n");
    for (int a = 0; a < 4; a++) repeat("선형탐사", 100000, alphas[a], 20, 0, used, bucket_len);

    printf("\n[선형 탐사, 200번 반복, 테이블 크기 두 가지]\n");
    for (int s = 0; s < 2; s++)
        for (int a = 0; a < 4; a++) repeat("선형탐사", sizes[s], alphas[a], 200, 0, used, bucket_len);

    printf("\n[체이닝, 20번 반복]  식: 1 + α/2\n");
    for (int a = 0; a < 4; a++) repeat("체이닝", 100000, alphas[a], 20, 1, used, bucket_len);

    free(used); free(bucket_len);
    return 0;
}
