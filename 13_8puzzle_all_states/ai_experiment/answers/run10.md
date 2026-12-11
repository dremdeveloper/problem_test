# 8-퍼즐 전체 상태 BFS (메모리 1MB 이하)

## 설계 아이디어

8-퍼즐의 배치는 숫자 0~8(0은 빈칸)을 늘어놓은 순열이므로 전체 9! = 362,880가지입니다. 그런데 완성된 배치에서 실제로 도달할 수 있는 배치는 그 절반인 181,440개뿐입니다(순열의 홀짝성이 바뀌지 않기 때문입니다).

메모리를 1MB(1,048,576바이트) 안에 맞추려고 다음과 같이 구성했습니다.

1. **순열 → 번호 변환(랭킹)**
   배치를 문자열이나 구조체로 저장하지 않고, 레머 코드(Lehmer code)로 0 ~ 362,879 사이의 정수 하나로 바꿉니다. 이렇게 하면 배치 하나를 배열 인덱스 하나로 다룰 수 있습니다.

2. **방문 기록과 거리를 한 배열로 합치기**
   `dist[362880]`을 `uint8_t`로 잡고, 아직 방문하지 않은 상태는 `0xFF`로 표시합니다. 최대 거리는 31이라 1바이트로 충분하고, 방문 배열을 따로 둘 필요가 없습니다.
   → 362,880바이트

3. **대기열은 3바이트씩 압축 저장**
   상태 번호는 최대 362,879 < 2^19이므로 3바이트에 들어갑니다. 각 상태는 대기열에 딱 한 번만 들어가고, 도달 가능한 상태는 181,440개이므로 대기열 크기는 181,440 × 3 = 544,320바이트면 충분합니다. 원형 버퍼 없이 단순한 선형 큐로도 넘칠 일이 없습니다.
   (번호를 `uint32_t`로 저장하면 181,440 × 4 = 725,760바이트가 되어 거리 배열과 합치면 1MB를 넘습니다.)

**합계: 362,880 + 544,320 = 907,200바이트 (약 886KB) < 1MB**

## 코드

```c
#include <stdio.h>
#include <stdint.h>

#define CELLS      9
#define TOTAL      362880          /* 9! : 가능한 모든 순열 수 */
#define REACHABLE  (TOTAL / 2)     /* 완성 배치에서 도달 가능한 상태 수 */
#define UNVISITED  0xFF
#define MAX_DEPTH  64              /* 거리 표용 여유 크기 (실제 최대는 31) */

/* k! (k = 0..8) */
static const uint32_t FACT[CELLS] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320};

/* 방문 기록 + 거리 (0xFF = 미방문) */
static uint8_t dist[TOTAL];

/* BFS 대기열: 상태 번호를 3바이트씩 저장 */
static uint8_t queue_buf[REACHABLE * 3];
static uint32_t q_head = 0, q_tail = 0;

static void q_push(uint32_t r)
{
    uint8_t *p = &queue_buf[q_tail * 3];
    p[0] = (uint8_t)(r & 0xFF);
    p[1] = (uint8_t)((r >> 8) & 0xFF);
    p[2] = (uint8_t)((r >> 16) & 0xFF);
    q_tail++;
}

static uint32_t q_pop(void)
{
    const uint8_t *p = &queue_buf[q_head * 3];
    q_head++;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

/* 배치(순열) -> 번호 (레머 코드) */
static uint32_t rank_of(const uint8_t b[CELLS])
{
    uint32_t r = 0;
    for (int i = 0; i < CELLS; i++) {
        int smaller = 0;
        for (int j = i + 1; j < CELLS; j++)
            if (b[j] < b[i]) smaller++;
        r += smaller * FACT[CELLS - 1 - i];
    }
    return r;
}

/* 번호 -> 배치(순열) */
static void unrank(uint32_t r, uint8_t b[CELLS])
{
    int used[CELLS] = {0};
    for (int i = 0; i < CELLS; i++) {
        uint32_t f = FACT[CELLS - 1 - i];
        int q = (int)(r / f);
        r %= f;
        for (int v = 0; v < CELLS; v++) {
            if (!used[v]) {
                if (q == 0) {
                    b[i] = (uint8_t)v;
                    used[v] = 1;
                    break;
                }
                q--;
            }
        }
    }
}

static void print_board(const uint8_t b[CELLS])
{
    for (int i = 0; i < CELLS; i++) {
        if (b[i] == 0) printf("  _");
        else           printf("%3d", b[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    static const int DR[4] = {-1, 1, 0, 0};
    static const int DC[4] = {0, 0, -1, 1};

    /* 1. 거리 배열 초기화 */
    for (uint32_t i = 0; i < TOTAL; i++)
        dist[i] = UNVISITED;

    /* 2. 완성 배치에서 시작 (0 = 빈칸) */
    const uint8_t goal[CELLS] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t goal_rank = rank_of(goal);
    dist[goal_rank] = 0;
    q_push(goal_rank);

    /* 3. 거꾸로 너비 우선 탐색 */
    uint8_t board[CELLS];
    while (q_head < q_tail) {
        uint32_t cur = q_pop();
        uint8_t d = dist[cur];
        unrank(cur, board);

        int blank = 0;
        while (board[blank] != 0) blank++;
        int br = blank / 3, bc = blank % 3;

        for (int k = 0; k < 4; k++) {
            int nr = br + DR[k], nc = bc + DC[k];
            if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
            int npos = nr * 3 + nc;

            /* 빈칸과 이웃 조각 교환 */
            board[blank] = board[npos];
            board[npos] = 0;

            uint32_t next = rank_of(board);
            if (dist[next] == UNVISITED) {
                dist[next] = (uint8_t)(d + 1);
                q_push(next);
            }

            /* 원래대로 되돌리기 */
            board[npos] = board[blank];
            board[blank] = 0;
        }
    }

    /* 4. 거리별 개수 집계 */
    uint32_t count[MAX_DEPTH] = {0};
    int max_d = 0;
    uint32_t reached = 0;
    for (uint32_t i = 0; i < TOTAL; i++) {
        if (dist[i] == UNVISITED) continue;
        count[dist[i]]++;
        reached++;
        if (dist[i] > max_d) max_d = dist[i];
    }

    /* 5. 표 출력 */
    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int d = 0; d <= max_d; d++)
        printf("%4d | %7u\n", d, count[d]);
    printf("-----+---------\n");
    printf("합계 | %7u\n\n", reached);

    /* 6. 가장 오래 걸리는 배치 출력 */
    printf("최대 이동 횟수: %d (배치 %u개)\n", max_d, count[max_d]);
    for (uint32_t i = 0; i < TOTAL; i++) {
        if (dist[i] == max_d) {
            unrank(i, board);
            print_board(board);
            printf("\n");
        }
    }

    printf("사용 메모리: dist %zu B + queue %zu B = %zu B\n",
           sizeof(dist), sizeof(queue_buf),
           sizeof(dist) + sizeof(queue_buf));
    return 0;
}
```

컴파일과 실행:

```
gcc -O2 -o puzzle8 puzzle8.c
./puzzle8
```

## 예상 결과

8-퍼즐에서 알려진 결과대로라면 다음과 같이 나와야 합니다.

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

합계는 181,440개이고, 가장 많이 움직여야 하는 배치는 31수짜리 2개입니다.

```
  8  6  7        6  4  7
  2  5  4        8  5  _
  3  _  1        3  2  1
```

(출력 순서는 상태 번호 순이라 위 두 배치의 순서는 다르게 나올 수 있습니다.)

## 참고: 메모리를 더 줄이고 싶다면

- **대기열을 아예 없애는 방법**: 거리 d인 상태를 찾기 위해 `dist` 배열 전체를 훑고, 그 이웃 중 미방문인 것을 d+1로 표시하는 식으로 "층 단위 스캔"을 하면 대기열 없이 `dist` 배열(362,880바이트)만으로 같은 결과를 얻습니다. 대신 층마다 배열 전체를 훑으므로 32번 정도 반복하게 되어 조금 느려집니다.
- **원형 대기열**: BFS 대기열에는 동시에 인접한 두 층 정도만 들어 있으므로(위 표 기준 최대 약 4만 4천 개), 65,536칸짜리 원형 버퍼(`uint32_t`로 256KB)로도 동작합니다. 다만 이 경우는 층 크기를 미리 알아야 안전하므로, 위 코드처럼 도달 가능 상태 수만큼 3바이트로 잡는 쪽이 보장이 확실합니다.
