8-퍼즐의 모든 배치를 완성 상태에서 거꾸로 BFS로 훑어서, 거리별 개수와 가장 먼 배치를 출력하는 C 코드를 짜 드리겠습니다. 핵심은 **메모리 1MB 제한**을 어떻게 지키느냐입니다.

## 설계 아이디어

### 1. 배치를 번호 하나로 바꾸기 (순열 순위, Lehmer code)

3×3 판에 0(빈칸)~8을 놓는 방법은 9! = 362,880가지입니다. 각 배치를 0 ~ 362,879 사이의 정수 하나로 바꾸면(순열의 사전순 순위), 해시 테이블 없이 **배열 인덱스로 바로** 방문 여부와 거리를 저장할 수 있습니다.

- 순위 계산: i번째 자리에 대해 "오른쪽에 있는 더 작은 수의 개수 × (8-i)!"를 모두 더합니다.
- 역변환(순위 → 배치)도 같은 원리로 몫과 나머지를 차례로 구하면 됩니다.

### 2. 거리 배열 = 방문 기록

거리는 최대 31을 넘지 않으므로 `uint8_t` 하나로 충분합니다. 아직 방문하지 않은 칸은 `0xFF`로 두면 **방문 배열을 따로 둘 필요가 없습니다.**

- `dist[362880]` → 362,880바이트 (약 354KB)

### 3. 대기열은 원형 큐로 작게

모든 상태를 큐에 넣는다고 생각하면 `uint32_t` × 362,880 = 약 1.45MB라서 제한을 넘습니다. 하지만 BFS 큐에는 **어느 순간이든 "현재 거리 d의 일부 + 다음 거리 d+1의 일부"만** 들어 있습니다. 8-퍼즐에서 한 거리에 속한 배치 수는 많아야 2만 4천 개 정도이고, 인접한 두 거리를 합쳐도 4만 5천 개를 넘지 않습니다. 그래서 크기 65,536(2^16)짜리 원형 큐면 충분합니다.

- `queue[65536]` (`uint32_t`) → 262,144바이트 (256KB)

혹시 모를 경우를 대비해 큐가 넘치면 에러를 내도록 검사도 넣었습니다.

### 합계

| 용도 | 크기 |
|---|---|
| 거리 + 방문 기록 (`dist`) | 362,880 B |
| 탐색 대기열 (`queue`) | 262,144 B |
| 거리별 개수 등 기타 | 수백 B |
| **합계** | **약 625,000 B (≈ 610KB)** → 1MB(1,048,576 B) 이하 |

## 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define N          9            /* 칸 수 (3x3) */
#define TOTAL      362880       /* 9! : 가능한 모든 배치 수 */
#define QCAP       65536        /* 원형 큐 크기 (2의 거듭제곱) */
#define QMASK      (QCAP - 1)
#define UNVISITED  0xFF
#define MAXD       64           /* 거리 표 크기 (실제 최대 거리는 31) */

static uint8_t  dist[TOTAL];    /* 거리 겸 방문 기록 */
static uint32_t queue[QCAP];    /* BFS 대기열 (원형 큐) */
static uint32_t cnt[MAXD];      /* 거리별 배치 수 */

/* 자리 i에 곱할 가중치 (8-i)! */
static const uint32_t fact[N] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

/* 배치(순열) -> 순위 */
static uint32_t rank_perm(const uint8_t p[N])
{
    uint32_t r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i]) smaller++;
        r += (uint32_t)smaller * fact[i];
    }
    return r;
}

/* 순위 -> 배치(순열) */
static void unrank_perm(uint32_t r, uint8_t p[N])
{
    int used[N] = {0};
    for (int i = 0; i < N; i++) {
        int k = (int)(r / fact[i]);
        r %= fact[i];
        for (int v = 0; v < N; v++) {
            if (used[v]) continue;
            if (k == 0) {
                p[i] = (uint8_t)v;
                used[v] = 1;
                break;
            }
            k--;
        }
    }
}

static void print_board(const uint8_t p[N])
{
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            uint8_t t = p[r * 3 + c];
            if (t == 0) printf(" _");
            else        printf(" %d", t);
        }
        printf("\n");
    }
}

int main(void)
{
    /* 완성 배치: 1 2 3 / 4 5 6 / 7 8 _ (0이 빈칸) */
    const uint8_t goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};

    /* 빈칸을 움직일 방향: 위, 아래, 왼쪽, 오른쪽 */
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    memset(dist, UNVISITED, sizeof dist);

    uint32_t head = 0, tail = 0;   /* 계속 증가하는 카운터, 인덱스는 & QMASK */
    uint32_t start = rank_perm(goal);

    dist[start] = 0;
    cnt[0] = 1;
    queue[tail++ & QMASK] = start;

    int maxd = 0;
    uint32_t reached = 1;

    while (head != tail) {
        uint32_t cur = queue[head++ & QMASK];
        uint8_t  d   = dist[cur];

        uint8_t p[N];
        unrank_perm(cur, p);

        int z = 0;                     /* 빈칸 위치 */
        while (p[z] != 0) z++;
        int zr = z / 3, zc = z % 3;

        for (int k = 0; k < 4; k++) {
            int nr = zr + dr[k], nc = zc + dc[k];
            if (nr < 0 || nr >= 3 || nc < 0 || nc >= 3) continue;

            int nz = nr * 3 + nc;
            /* 빈칸과 이웃 조각 교환 */
            p[z] = p[nz];
            p[nz] = 0;

            uint32_t nxt = rank_perm(p);
            if (dist[nxt] == UNVISITED) {
                if (tail - head >= QCAP) {
                    fprintf(stderr, "큐 용량 초과! QCAP을 늘리세요.\n");
                    return 1;
                }
                dist[nxt] = (uint8_t)(d + 1);
                cnt[d + 1]++;
                if (d + 1 > maxd) maxd = d + 1;
                reached++;
                queue[tail++ & QMASK] = nxt;
            }

            /* 원래대로 되돌리기 */
            p[nz] = p[z];
            p[z] = 0;
        }
    }

    /* 거리별 개수 표 */
    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int d = 0; d <= maxd; d++)
        printf("%4d | %7u\n", d, cnt[d]);
    printf("-----+---------\n");
    printf("합계 | %7u (전체 9! = %d 중 도달 가능한 배치)\n\n", reached, TOTAL);

    /* 가장 많이 움직여야 하는 배치들 */
    printf("최대 거리: %d수\n", maxd);
    printf("해당 배치:\n");
    for (uint32_t i = 0; i < TOTAL; i++) {
        if (dist[i] == maxd) {
            uint8_t p[N];
            unrank_perm(i, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("사용 메모리: dist %zu B + queue %zu B + cnt %zu B = %zu B\n",
           sizeof dist, sizeof queue, sizeof cnt,
           sizeof dist + sizeof queue + sizeof cnt);

    return 0;
}
```

컴파일과 실행:

```
gcc -O2 -o puzzle8 puzzle8.c
./puzzle8
```

## 예상 출력

8-퍼즐에 대해 알려진 결과대로라면 다음과 같이 나와야 합니다.

```
거리 | 배치 수
-----+---------
   0 |       1
   1 |       2
   2 |       4
   3 |       8
   4 |      16
   5 |      20
   6 |      39
   7 |      62
   8 |     116
   9 |     152
  10 |     286
  11 |     396
  12 |     748
  13 |    1024
  14 |    1893
  15 |    2512
  16 |    4485
  17 |    5638
  18 |    9529
  19 |   10878
  20 |   16993
  21 |   17110
  22 |   23952
  23 |   20224
  24 |   24047
  25 |   15578
  26 |   14560
  27 |    6274
  28 |    3910
  29 |     760
  30 |     221
  31 |       2
-----+---------
합계 |  181440 (전체 9! = 362880 중 도달 가능한 배치)

최대 거리: 31수
해당 배치:
 8 6 7
 2 5 4
 3 _ 1

 6 4 7
 8 5 _
 3 2 1

사용 메모리: dist 362880 B + queue 262144 B + cnt 256 B = 625280 B
```

## 몇 가지 짚어 둘 점

- **절반만 도달 가능**: 9! = 362,880개 중 완성 배치에서 갈 수 있는 것은 정확히 절반인 181,440개입니다. 조각을 한 번 움직일 때마다 순열의 "반전 수 홀짝"과 빈칸 위치가 함께 바뀌는 규칙(패리티 불변량) 때문에, 나머지 절반은 아무리 움직여도 완성할 수 없습니다. 그런 배치는 `dist`에 `0xFF`로 남습니다.
- **최대 거리 31**: 가장 어려운 배치는 31번 움직여야 풀리며, 그런 배치는 딱 2개입니다.
- **거꾸로 BFS가 정당한 이유**: 조각 이동은 되돌릴 수 있으므로(A→B가 가능하면 B→A도 가능) 완성 배치에서 X까지의 거리 = X에서 완성 배치까지의 거리입니다. 그래서 완성 배치 하나에서 BFS 한 번만 돌리면 모든 배치의 최소 이동 횟수가 한꺼번에 나옵니다.
- **메모리를 더 줄이고 싶다면**:
  - 거리를 4비트씩 두 칸에 묶으면(니블 저장, 최대 31이라 5비트가 필요하므로 실제로는 "거리 mod 3" 같은 트릭과 함께 써야 함) `dist`를 절반 이하로 줄일 수 있습니다.
  - 큐를 아예 없애고 "거리가 d인 칸을 전부 훑어서 d+1을 채우는" 층별 스캔 방식을 쓰면 큐 메모리 256KB가 0이 됩니다. 대신 매 층마다 362,880칸을 다 훑으므로 시간은 조금 더 걸립니다(32층 × 36만 칸이라 그래도 금방 끝납니다).
