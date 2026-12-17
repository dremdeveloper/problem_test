/*
 * 8-퍼즐 공통 코드: 순열 번호(0 ~ 9! - 1) 매기기와 되돌리기, 빈칸 옮기기
 * 배치는 길이 9 배열로 나타내고 0이 빈칸입니다. 완성 배치는 1 2 3 4 5 6 7 8 0입니다.
 *
 * 순열 번호: 앞에서부터 "아직 안 쓴 숫자 중 몇 번째로 작은가"를 세어
 * 팩토리얼 자리값으로 더합니다(레머 코드). 9개 숫자의 순열 362,880개가
 * 0부터 362,879까지 빈틈없이 하나씩 번호를 받습니다.
 */
#ifndef PUZZLE_COMMON_H
#define PUZZLE_COMMON_H
#include <string.h>

#define STATES 362880   /* 9! */

static const int FACT[10] = { 1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880 };

static int rank_of(const int p[9])
{
    int r = 0;
    for (int i = 0; i < 9; i++) {
        int smaller_after = 0;              /* p[i]보다 작은 숫자가 뒤에 몇 개 */
        for (int j = i + 1; j < 9; j++)
            if (p[j] < p[i]) smaller_after++;
        r += smaller_after * FACT[8 - i];
    }
    return r;
}

static void unrank(int r, int p[9])
{
    int used[9] = { 0 };
    for (int i = 0; i < 9; i++) {
        int k = r / FACT[8 - i];            /* 안 쓴 숫자 중 k번째(0부터) */
        r %= FACT[8 - i];
        for (int v = 0; v < 9; v++) {
            if (used[v]) continue;
            if (k == 0) { p[i] = v; used[v] = 1; break; }
            k--;
        }
    }
}

/* 배치 p에서 빈칸을 옮겨 만들 수 있는 이웃 배치의 번호를 out에 담고 개수를 돌려줍니다. */
static int neighbors(const int p[9], int out[4])
{
    static const int dr[4] = { -1, 1, 0, 0 }, dc[4] = { 0, 0, -1, 1 };
    int blank = 0;
    while (p[blank] != 0) blank++;
    int row = blank / 3, col = blank % 3, count = 0;
    for (int d = 0; d < 4; d++) {
        int nr = row + dr[d], nc = col + dc[d];
        if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
        int q[9];
        memcpy(q, p, sizeof q);
        q[blank] = q[nr * 3 + nc];          /* 옆 조각을 빈칸으로 밀기 */
        q[nr * 3 + nc] = 0;
        out[count++] = rank_of(q);
    }
    return count;
}

/* 빈칸을 뺀 8개 숫자의 뒤바뀐 쌍(역순 쌍) 개수의 홀짝 */
__attribute__((unused)) static int inversion_parity(const int p[9])
{
    int inv = 0;
    for (int i = 0; i < 9; i++)
        for (int j = i + 1; j < 9; j++)
            if (p[i] && p[j] && p[i] > p[j]) inv++;
    return inv % 2;
}

__attribute__((unused)) static void print_board(const int p[9])
{
    for (int i = 0; i < 9; i++) printf("%d%s", p[i], i % 3 == 2 ? "\n" : " ");
}
#endif
