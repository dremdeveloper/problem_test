# 8-퍼즐 전체 상태 역방향 BFS (메모리 1MB 이하)

## 먼저 메모리 계산

8-퍼즐의 배치는 숫자 8개와 빈칸 1개를 9칸에 늘어놓는 순열이므로 모두 9! = 362,880가지입니다. (이 중 완성 배치에서 실제로 도달할 수 있는 것은 절반인 181,440개입니다. 나머지 절반은 홀짝성이 달라서 절대 풀리지 않습니다.)

흔히 하는 방식대로 짜면 메모리가 이렇게 듭니다.

| 용도 | 흔한 구현 | 크기 |
|---|---|---|
| 방문 기록 | `bool visited[362880]` | 약 354KB |
| 거리 저장 | `int dist[362880]` | 약 1.38MB |
| 대기열 | `int queue[362880]` | 약 1.38MB |

이러면 1MB를 훌쩍 넘습니다. 그래서 두 가지를 바꿉니다.

1. **배치를 정수 번호로 바꿉니다.** 순열을 0 ~ 362,879 사이의 번호로 바꾸는 순열 순위(Lehmer 코드, 팩토리얼 진법) 방식을 씁니다. 그러면 배열 인덱스로 바로 쓸 수 있습니다.
2. **방문 기록과 거리를 1바이트 배열 하나로 합칩니다.** 8-퍼즐의 최대 거리는 31이라 1바이트(0~254)면 충분하고, 255(0xFF)를 "아직 방문 안 함"으로 쓰면 방문 배열이 따로 필요 없습니다. → 362,880바이트(약 354KB)
3. **대기열을 아예 없앱니다.** 대기열에 번호를 4바이트로 넣으면 최악의 경우 1.38MB, 3바이트로 꽉 채워 넣어도 1,088,640바이트로 1MB(1,048,576바이트)를 넘습니다. 대신 "층별 스캔" 방식을 씁니다. 거리 배열 전체를 훑으면서 거리가 d인 배치만 골라 이웃을 d+1로 표시하고, 그다음 d+1을 훑는 식입니다. 대기열에 꺼낼 순서를 저장하는 대신, 거리 배열 자체가 대기열 역할을 합니다.

결과적으로 탐색에 쓰는 메모리는 거리 배열 362,880바이트 + 거리별 개수 표(정수 몇십 개) 정도로, 1MB의 약 35%만 씁니다.

시간은 최대 거리 31이므로 배열을 32번 정도 훑는 것(약 1,160만 번 비교)이고, 실제로 순열을 복원하고 이웃을 만드는 작업은 도달 가능한 181,440개에 대해서만 한 번씩 일어나므로 1초도 안 걸립니다.

## 코드

```c
#include <stdio.h>
#include <string.h>

#define N 9                 /* 칸 수 */
#define TOTAL 362880        /* 9! */
#define UNVISITED 0xFF      /* 아직 방문하지 않은 배치 */
#define MAX_DEPTH 64        /* 거리 표 크기 (실제 최대는 31) */

/* 방문 기록 + 거리 저장을 겸하는 유일한 큰 배열: 362,880바이트 */
static unsigned char dist[TOTAL];

static const int fact[N] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320};

/* 순열 -> 번호 (0 ~ 9!-1) */
static int rank_perm(const unsigned char *p)
{
    int r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i])
                smaller++;
        r += smaller * fact[N - 1 - i];
    }
    return r;
}

/* 번호 -> 순열 */
static void unrank_perm(int r, unsigned char *p)
{
    unsigned char used[N] = {0};
    for (int i = 0; i < N; i++) {
        int f = fact[N - 1 - i];
        int k = r / f;
        r %= f;
        for (int v = 0; v < N; v++) {
            if (used[v])
                continue;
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
        if (p[i] == 0)
            printf("  _");
        else
            printf("%3d", p[i]);
        if (i % 3 == 2)
            printf("\n");
    }
}

int main(void)
{
    /* 0은 빈칸. 완성 배치: 1 2 3 / 4 5 6 / 7 8 _ */
    const unsigned char goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    long count[MAX_DEPTH] = {0};
    unsigned char board[N];

    memset(dist, UNVISITED, sizeof(dist));
    dist[rank_perm(goal)] = 0;
    count[0] = 1;

    int max_depth = 0;

    /* 층별 BFS: 거리 d인 배치를 모두 찾아 이웃을 d+1로 표시 */
    for (int d = 0; d < MAX_DEPTH - 1; d++) {
        long found = 0;

        for (int r = 0; r < TOTAL; r++) {
            if (dist[r] != d)
                continue;

            unrank_perm(r, board);

            int blank = 0;
            while (board[blank] != 0)
                blank++;
            int br = blank / 3, bc = blank % 3;

            for (int k = 0; k < 4; k++) {
                int nr = br + dr[k], nc = bc + dc[k];
                if (nr < 0 || nr > 2 || nc < 0 || nc > 2)
                    continue;
                int nb = nr * 3 + nc;

                /* 빈칸과 이웃 조각 교환 */
                board[blank] = board[nb];
                board[nb] = 0;

                int nrank = rank_perm(board);
                if (dist[nrank] == UNVISITED) {
                    dist[nrank] = (unsigned char)(d + 1);
                    found++;
                }

                /* 원상 복구 */
                board[nb] = board[blank];
                board[blank] = 0;
            }
        }

        if (found == 0)
            break;          /* 더 이상 새 배치가 없으면 탐색 끝 */
        count[d + 1] = found;
        max_depth = d + 1;
    }

    /* 거리별 배치 수 표 */
    long total = 0;
    printf("+------+-----------+\n");
    printf("| 거리 | 배치 수   |\n");
    printf("+------+-----------+\n");
    for (int d = 0; d <= max_depth; d++) {
        printf("| %4d | %9ld |\n", d, count[d]);
        total += count[d];
    }
    printf("+------+-----------+\n");
    printf("| 합계 | %9ld |\n", total);
    printf("+------+-----------+\n\n");

    /* 가장 많이 움직여야 풀리는 배치 출력 */
    printf("최대 거리: %d수, 해당 배치 %ld개\n\n", max_depth, count[max_depth]);
    for (int r = 0; r < TOTAL; r++) {
        if (dist[r] == max_depth) {
            unrank_perm(r, board);
            print_board(board);
            printf("\n");
        }
    }

    printf("탐색에 쓴 메모리: 거리 배열 %zu바이트 + 개수 표 %zu바이트\n",
           sizeof(dist), sizeof(count));
    return 0;
}
```

컴파일은 `gcc -O2 -std=c99 -o puzzle8 puzzle8.c` 정도면 됩니다.

## 예상 출력

알려진 결과대로라면 다음과 같이 나와야 합니다.

| 거리 | 배치 수 | 거리 | 배치 수 |
|---:|---:|---:|---:|
| 0 | 1 | 16 | 4,485 |
| 1 | 2 | 17 | 5,638 |
| 2 | 4 | 18 | 9,529 |
| 3 | 8 | 19 | 10,878 |
| 4 | 16 | 20 | 16,993 |
| 5 | 20 | 21 | 17,110 |
| 6 | 39 | 22 | 23,952 |
| 7 | 62 | 23 | 20,224 |
| 8 | 116 | 24 | 24,047 |
| 9 | 152 | 25 | 15,578 |
| 10 | 286 | 26 | 14,560 |
| 11 | 396 | 27 | 6,274 |
| 12 | 748 | 28 | 3,910 |
| 13 | 1,024 | 29 | 760 |
| 14 | 1,893 | 30 | 221 |
| 15 | 2,512 | 31 | 2 |

합계는 181,440(= 9!/2)입니다.

가장 어려운 배치는 31수짜리 2개로, 아래 두 배치입니다(출력 순서는 번호 순이라 다를 수 있습니다).

```
  6  4  7        8  6  7
  8  5  _        2  5  4
  3  2  1        3  _  1
```

## 참고

- **대기열을 꼭 쓰고 싶다면** 원형 대기열을 쓰는 방법도 있습니다. BFS 대기열에는 한 번에 많아야 "현재 층 일부 + 다음 층 일부"만 들어 있으므로, 실제로 필요한 칸 수는 가장 큰 층(약 2만 4천 개) 근처 크기입니다. 다만 그 크기를 미리 안다는 전제가 들어가므로, 처음 탐색할 때는 위의 층별 스캔이 메모리 상한을 확실하게 보장하는 쪽입니다.
- 거리를 더 줄이고 싶으면 최대 거리 31이 5비트에 들어가므로 비트 단위로 묶을 수도 있지만, 이미 354KB라 1MB 조건에서는 필요 없습니다.
- 도달할 수 없는 절반(181,440개)은 끝까지 `0xFF`로 남습니다. 이 배치들은 홀짝성 때문에 풀 수 없는 배치들입니다.
