/*
 * 문제 06: 스택 하나로 정렬할 수 있는 순열 세기
 *
 *  1. 모든 순열을 만들어 직접 확인(N = 1~8). 문제가 예상하는 "흔한 답"과 같은 방법입니다.
 *  2. 정렬할 수 없는 순열과 2, 3, 1 모양(가운데가 가장 크고 끝이 가장 작은 세 수)을 품은 순열이
 *     정확히 같은지 확인(N = 1~8).
 *  3. 가장 큰 수 N의 위치로 나눈 점화식 S(n) = Σ S(k) S(n-1-k)로 N = 15를 계산.
 *  4. 확장: 스택에 동시에 담을 수 있는 수가 K개로 제한될 때(K = 1, 2, 3).
 *
 * 정렬 과정: 수가 들어오면 스택에 넣고, 스택 맨 위가 다음에 내보낼 수이면 바로 꺼냅니다.
 * 꺼낼 수 있을 때 바로 꺼내는 것이 스택 높이를 가장 낮게 유지하므로, 이 과정이 실패하거나
 * 높이가 K를 넘으면 어떤 방법으로도 정렬할 수 없습니다.
 */
#include <stdio.h>
#include <time.h>

/* 정렬하는 동안 가장 높았던 스택 높이, 정렬할 수 없으면 -1 */
static int max_stack_height(const int* p, int n) {
    int stack[16], top = 0, next = 1, highest = 0;
    for (int i = 0; i < n; i++) {
        stack[top++] = p[i];
        if (top > highest) highest = top;
        while (top > 0 && stack[top - 1] == next) { top--; next++; }
    }
    return top == 0 ? highest : -1;
}

static int has_231(const int* p, int n) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++)
                if (p[k] < p[i] && p[i] < p[j]) return 1;
    return 0;
}

static int perm[16], used[16];
static long long count_all, count_by_k[4], mismatch_231;

static void enumerate(int depth, int n) {
    if (depth == n) {
        int h = max_stack_height(perm, n);
        if (h >= 0) count_all++;
        for (int k = 1; k <= 3; k++) if (h >= 0 && h <= k) count_by_k[k]++;
        if ((h >= 0) == has_231(perm, n)) mismatch_231++;   /* 정렬 가능 ⇔ 231 없음 이어야 함 */
        return;
    }
    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = 1; perm[depth] = v;
            enumerate(depth + 1, n);
            used[v] = 0;
        }
    }
}

/* 높이가 K를 넘지 않는 산 모양 경로(넣기 = 위로, 꺼내기 = 아래로)의 수 */
static long long paths_with_height_limit(int n, int k) {
    long long ways[64] = {0}, next_ways[64];
    ways[0] = 1;
    for (int step = 0; step < 2 * n; step++) {
        for (int h = 0; h <= k; h++) next_ways[h] = 0;
        for (int h = 0; h <= k; h++) {
            if (h + 1 <= k) next_ways[h + 1] += ways[h];
            if (h - 1 >= 0) next_ways[h - 1] += ways[h];
        }
        for (int h = 0; h <= k; h++) ways[h] = next_ways[h];
    }
    return ways[0];
}

int main(void) {
    printf("N | 전부 확인 | 231 모양과 불일치 | K=1 | K=2 | K=3 | 경로 수 K=2 | 경로 수 K=3\n");
    for (int n = 1; n <= 8; n++) {
        count_all = mismatch_231 = 0;
        for (int k = 0; k < 4; k++) count_by_k[k] = 0;
        clock_t t = clock();
        enumerate(0, n);
        (void)t;
        printf("%d | %lld | %lld | %lld | %lld | %lld | %lld | %lld\n", n, count_all, mismatch_231,
               count_by_k[1], count_by_k[2], count_by_k[3],
               paths_with_height_limit(n, 2), paths_with_height_limit(n, 3));
    }

    /* 점화식으로 N = 15 */
    long long s[16] = {1};
    for (int n = 1; n <= 15; n++) {
        s[n] = 0;
        for (int k = 0; k < n; k++) s[n] += s[k] * s[n - 1 - k];
    }
    printf("점화식: N = 15일 때 %lld개 (경로 수로 계산하면 %lld개)\n", s[15], paths_with_height_limit(15, 15));
    printf("확장: N = 15, K = 2일 때 %lld개, K = 3일 때 %lld개\n",
           paths_with_height_limit(15, 2), paths_with_height_limit(15, 3));

    /* 흔한 답(모든 순열 확인)의 시간 어림: N = 10을 재서 15!/10!배 */
    count_all = 0;
    clock_t t = clock();
    enumerate(0, 10);
    double sec = (double)(clock() - t) / CLOCKS_PER_SEC;
    double factor = 11.0 * 12 * 13 * 14 * 15;
    printf("모든 순열 확인: N = 10에 %.2f초 → N = 15는 약 %.0f초(약 %.0f시간)로 예상\n",
           sec, sec * factor, sec * factor / 3600);
    return 0;
}
