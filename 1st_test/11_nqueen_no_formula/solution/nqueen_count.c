/*
 * 문제 11: N-Queen 해의 개수와 "그럴듯한 공식"의 반박
 *
 * 1) 12장과 같은 방식의 백트래킹으로 N = 1 ~ 14의 해의 개수를 셉니다.
 *    행마다 퀸을 하나씩 놓고, 같은 열과 두 대각선에 퀸이 있으면 건너뜁니다.
 * 2) N = 1 ~ 10 값만 가지고 그 10개 점을 정확히 지나는 9차 다항식을 만들어
 *    N = 11 ~ 14를 예측합니다. AI가 "공식"이라며 내놓을 수 있는 가장 단순한 예입니다.
 *    점이 1, 2, ..., 10처럼 1씩 떨어져 있으면 차분표(이웃한 값의 차를 거듭 구한 표)로
 *    정수 계산만 써서 정확히 예측할 수 있습니다.
 */
#include <stdio.h>
#include <time.h>

#define MAX_N 16

static int n;
static int used_col[MAX_N];
static int used_diag1[2 * MAX_N];   /* 행 + 열이 같은 대각선 */
static int used_diag2[2 * MAX_N];   /* 행 - 열 + (n - 1)이 같은 대각선 */
static long long solutions;

static void place(int row)
{
    if (row == n) {               /* 모든 행에 퀸을 놓았으면 해 하나 */
        solutions++;
        return;
    }
    for (int col = 0; col < n; col++) {
        int d1 = row + col, d2 = row - col + n - 1;
        if (used_col[col] || used_diag1[d1] || used_diag2[d2])
            continue;             /* 공격받는 칸은 건너뜀(가지치기) */
        used_col[col] = used_diag1[d1] = used_diag2[d2] = 1;
        place(row + 1);
        used_col[col] = used_diag1[d1] = used_diag2[d2] = 0;   /* 되돌리기 */
    }
}

int main(void)
{
    long long count[MAX_N] = { 0 };
    printf("[1] 백트래킹으로 센 해의 개수\n");
    for (n = 1; n <= 14; n++) {
        clock_t start = clock();
        solutions = 0;
        place(0);
        count[n] = solutions;
        printf("  N=%2d: %8lld  (%.3f초)\n", n, solutions,
               (double)(clock() - start) / CLOCKS_PER_SEC);
    }

    /* 차분표: diff[k][i]는 k번째 차분. 9차 다항식이면 9번째 차분이 모두 같습니다. */
    printf("\n[2] N = 1 ~ 10을 정확히 지나는 9차 다항식으로 예측\n");
    long long diff[10][14];
    for (int i = 0; i < 10; i++) diff[0][i] = count[i + 1];
    for (int k = 1; k < 10; k++)
        for (int i = 0; i + k < 10; i++)
            diff[k][i] = diff[k - 1][i + 1] - diff[k - 1][i];

    /* 9번째 차분을 그대로 두고 표를 오른쪽으로 늘리면 다음 값이 나옵니다.
       k번째 줄의 새 값 = 그 줄의 마지막 값 + 바로 아래 줄에 방금 늘린 값 */
    int len[10];
    for (int k = 0; k < 10; k++) len[k] = 10 - k;
    for (int step = 0; step < 4; step++) {
        diff[9][len[9]] = diff[9][len[9] - 1];
        len[9]++;
        for (int k = 8; k >= 0; k--) {
            diff[k][len[k]] = diff[k][len[k] - 1] + diff[k + 1][len[k + 1] - 1];
            len[k]++;
        }
    }
    /* 확인: 늘린 표가 N = 1 ~ 10 값을 그대로 지나는지 */
    int fits = 1;
    for (int i = 0; i < 10; i++) if (diff[0][i] != count[i + 1]) fits = 0;
    printf("  N = 1 ~ 10을 모두 지남: %s\n", fits ? "예" : "아니오");
    for (int x = 11; x <= 14; x++)
        printf("  N=%2d: 다항식 예측 %10lld, 실제 %8lld\n", x, diff[0][x - 1], count[x]);
    return 0;
}
