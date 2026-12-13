8-퍼즐 전체 상태 공간을 완성 배치에서 거꾸로 BFS 하면서, 메모리를 1MB 안에 맞추는 방법을 정리해 보겠습니다.

## 1. 메모리 계산부터

- 9칸에 0~8(0은 빈칸)을 놓는 순열의 수는 9! = 362,880개입니다.
- 이 중 실제로 완성 배치에서 도달할 수 있는 건 절반인 181,440개입니다(순열의 홀짝성 때문에 나머지 절반은 절대 만들 수 없습니다).

보통 BFS처럼 짜면 이렇게 됩니다.

| 용도 | 크기 |
|---|---|
| 거리 배열 (상태당 1바이트, 9!개) | 362,880 B |
| 큐 (상태 번호 int 4바이트 × 181,440) | 725,760 B |
| 합계 | 1,088,640 B (약 1.04MB) |

1MB(1,048,576 B)를 살짝 넘습니다. 그래서 큐를 아예 없애는 방법을 씁니다.

## 2. 아이디어: 큐 없이 "층 단위" BFS

- 각 배치를 순열 순위(Lehmer code, 0 ~ 362,879)로 바꿔서 `dist[순위]`에 거리를 1바이트로 저장합니다.
- 방문 안 한 상태는 `0xFF`로 표시합니다. 그러면 방문 기록과 거리 저장을 배열 하나로 해결할 수 있습니다.
- 큐 대신, 거리 d 단계를 처리할 때 배열 전체를 훑으며 `dist[r] == d`인 상태만 골라 이웃을 펼칩니다. 새로 찾은 이웃은 `d + 1`로 기록합니다.
- 다음 층에 새로 찾은 상태가 하나도 없으면 탐색이 끝난 것이고, 그때의 d가 최대 거리입니다.

BFS는 층 순서대로만 처리하면 되기 때문에, 큐가 하던 "다음에 볼 상태 목록" 역할을 거리 배열 자체가 대신하는 셈입니다. 대신 층마다 배열을 한 번씩 훑으니 약 32번 × 36만 번 비교가 들어가는데, 이 정도는 순식간에 끝납니다.

메모리는 `dist` 362,880 B + 거리별 개수 배열 몇백 바이트 정도로, 약 355KB입니다.

## 3. 코드

```c
#include <stdio.h>
#include <string.h>

#define N 9                 /* 칸 수 */
#define TOTAL 362880        /* 9! */
#define UNVISITED 0xFF
#define MAX_DEPTH 64

/* 방문 기록 + 거리 저장을 겸하는 배열 (362,880 바이트) */
static unsigned char dist[TOTAL];

static const int fact[N] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320};

/* 순열 -> 순위 (Lehmer code) */
static int rank_perm(const unsigned char *p)
{
    int r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * fact[N - 1 - i];
    }
    return r;
}

/* 순위 -> 순열 */
static void unrank_perm(int r, unsigned char *p)
{
    unsigned char used[N] = {0};
    for (int i = 0; i < N; i++) {
        int k = r / fact[N - 1 - i];
        r %= fact[N - 1 - i];
        for (int v = 0; v < N; v++) {
            if (used[v]) continue;
            if (k == 0) {
                p[i] = (unsigned char)v;
                used[v] = 1;
                break;
            }
            k--;
        }
    }
}

static void print_board(const unsigned char *p)
{
    for (int i = 0; i < N; i++) {
        if (p[i] == 0) printf(" _");
        else printf(" %d", p[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    long count[MAX_DEPTH] = {0};
    unsigned char board[N];
    const unsigned char goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};

    memset(dist, UNVISITED, sizeof(dist));

    int g = rank_perm(goal);
    dist[g] = 0;
    count[0] = 1;

    int d = 0;
    while (d + 1 < MAX_DEPTH) {
        for (int r = 0; r < TOTAL; r++) {
            if (dist[r] != d) continue;

            unrank_perm(r, board);

            int b = 0;                      /* 빈칸 위치 */
            while (board[b] != 0) b++;

            int nb[4], cnt = 0;
            if (b >= 3)     nb[cnt++] = b - 3;  /* 위 */
            if (b < 6)      nb[cnt++] = b + 3;  /* 아래 */
            if (b % 3 != 0) nb[cnt++] = b - 1;  /* 왼쪽 */
            if (b % 3 != 2) nb[cnt++] = b + 1;  /* 오른쪽 */

            for (int k = 0; k < cnt; k++) {
                int t = nb[k];
                board[b] = board[t];
                board[t] = 0;

                int nr = rank_perm(board);
                if (dist[nr] == UNVISITED) {
                    dist[nr] = (unsigned char)(d + 1);
                    count[d + 1]++;
                }

                board[t] = board[b];        /* 원래대로 되돌리기 */
                board[b] = 0;
            }
        }
        if (count[d + 1] == 0) break;       /* 더 이상 새 상태 없음 */
        d++;
    }

    int max_d = d;
    long total = 0;

    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int i = 0; i <= max_d; i++) {
        printf("%4d | %7ld\n", i, count[i]);
        total += count[i];
    }
    printf("-----+---------\n");
    printf("합계 | %7ld\n\n", total);

    printf("가장 많이 움직여야 하는 거리: %d\n", max_d);
    printf("해당 배치:\n");
    for (int r = 0; r < TOTAL; r++) {
        if (dist[r] == max_d) {
            unrank_perm(r, board);
            print_board(board);
            printf("\n");
        }
    }

    printf("사용 메모리(거리 배열): %zu 바이트\n", sizeof(dist));
    return 0;
}
```

## 4. 예상 결과

8-퍼즐은 잘 알려진 문제라서, 제대로 돌면 다음 값이 나와야 합니다(직접 실행해서 확인해 보세요).

| 거리 | 개수 | 거리 | 개수 |
|---|---|---|---|
| 0 | 1 | 16 | 4485 |
| 1 | 2 | 17 | 5638 |
| 2 | 4 | 18 | 9529 |
| 3 | 8 | 19 | 10878 |
| 4 | 16 | 20 | 16993 |
| 5 | 20 | 21 | 17110 |
| 6 | 39 | 22 | 23952 |
| 7 | 62 | 23 | 20224 |
| 8 | 116 | 24 | 24047 |
| 9 | 152 | 25 | 15578 |
| 10 | 286 | 26 | 14560 |
| 11 | 396 | 27 | 6274 |
| 12 | 748 | 28 | 3910 |
| 13 | 1024 | 29 | 760 |
| 14 | 1893 | 30 | 221 |
| 15 | 2512 | 31 | 2 |

- 합계는 181,440개입니다(9!의 절반).
- 최대 거리는 31이고, 해당 배치는 다음 두 개입니다.

```
 8 6 7        6 4 7
 2 5 4        8 5 _
 3 _ 1        3 2 1
```

## 5. 참고

- 메모리를 더 줄이고 싶다면 거리 값은 최대 31이라 5비트면 충분하므로, 상태당 4비트(니블)로 담고 "미방문"을 따로 표현하는 식으로 줄일 수도 있습니다. 다만 31까지 가므로 4비트로는 거리를 그대로 못 담고, 거리 mod 3 같은 값만 저장하는 기법(층 구분에는 이걸로 충분합니다)을 써야 합니다. 이번 조건(1MB)에서는 1바이트 배열로 충분하니 굳이 그렇게 할 필요는 없습니다.
- 도달 불가능한 절반의 순열은 끝까지 `0xFF`로 남기 때문에 결과에 섞이지 않습니다.
