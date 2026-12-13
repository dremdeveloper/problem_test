8-퍼즐의 모든 배치를 완성 상태에서 거꾸로 BFS로 돌려 보는 코드를 짜 드리겠습니다. 핵심은 1MB 안에 맞추는 것이라서, 먼저 메모리 계산부터 정리하겠습니다.

## 메모리를 어떻게 1MB 안에 넣는가

### 1. 배치를 정수 하나로 바꾸기 (순열 순위)

3×3 판의 배치는 0~8(0은 빈칸)의 순열이므로 경우의 수는 9! = 362,880개입니다. 순열을 **레머 코드(Lehmer code)** 로 0 ~ 362,879 사이 정수 하나에 1:1로 대응시키면, 배치를 문자열이나 배열로 저장하지 않고 배열 인덱스로 바로 쓸 수 있습니다. 해시 테이블이 필요 없습니다.

### 2. 방문 기록과 거리를 한 배열로 합치기

8-퍼즐의 최대 거리는 31이라 1바이트면 충분합니다. 그래서 `dist[362880]`(uint8_t) 하나를 두고 `0xFF`를 "아직 방문 안 함"으로 쓰면, 방문 배열을 따로 둘 필요가 없습니다.

- `dist`: 362,880바이트

### 3. 대기열은 3바이트 단위로 압축

순위 값의 최댓값은 362,879 < 2^19 = 524,288이므로 19비트면 됩니다. `uint32_t`(4바이트) 대신 3바이트에 담습니다.

그리고 대기열 크기는 9!이 아니라 **9!/2 = 181,440**이면 충분합니다. 8-퍼즐은 순열의 홀짝성(parity) 때문에 전체 배치 중 정확히 절반만 완성 상태에서 도달할 수 있고, BFS에서는 각 배치가 대기열에 딱 한 번만 들어가기 때문입니다. 그래서 대기열을 원형으로 돌릴 필요도 없이 일직선 배열로 씁니다.

- `queue`: 181,440 × 3 = 544,320바이트

### 합계

| 용도 | 크기 |
|---|---|
| 방문 기록 + 거리 (`dist`) | 362,880 B |
| 탐색 대기열 (`queue`) | 544,320 B |
| **합계** | **907,200 B (약 886 KiB)** |

1MB(1,048,576바이트)보다 약 14만 바이트 여유가 있습니다.

참고로 대기열을 `uint32_t`로 쓰면 181,440 × 4 = 725,760바이트가 되어 `dist`와 합치면 1,088,640바이트로 1MB를 넘습니다. 3바이트 압축이 필요한 이유가 여기 있습니다.

## 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define N_PERM     362880u   /* 9!  : 전체 순열 수            */
#define N_REACH    181440u   /* 9!/2: 완성 상태에서 도달 가능 */
#define UNVISITED  0xFF
#define MAX_DIST   64        /* 실제 최대 거리는 31 */

static const uint32_t fact[9] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320};

/* 방문 기록 + 거리: 362,880 B */
static uint8_t dist[N_PERM];
/* 탐색 대기열: 상태 하나당 3바이트, 181,440개 = 544,320 B */
static uint8_t queue[N_REACH * 3];

/* 배치(순열) -> 0 ~ 9!-1 사이 정수 (레머 코드) */
static uint32_t encode(const uint8_t p[9])
{
    uint32_t r = 0;
    for (int i = 0; i < 9; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 9; j++)
            if (p[j] < p[i]) smaller++;
        r += (uint32_t)smaller * fact[8 - i];
    }
    return r;
}

/* 정수 -> 배치(순열) */
static void decode(uint32_t r, uint8_t p[9])
{
    int used[9] = {0};
    for (int i = 0; i < 9; i++) {
        uint32_t f = fact[8 - i];
        int k = (int)(r / f);
        r %= f;
        for (int v = 0; v < 9; v++) {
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

static void q_put(uint32_t idx, uint32_t r)
{
    uint8_t *q = &queue[idx * 3];
    q[0] = (uint8_t)(r & 0xFF);
    q[1] = (uint8_t)((r >> 8) & 0xFF);
    q[2] = (uint8_t)((r >> 16) & 0xFF);
}

static uint32_t q_get(uint32_t idx)
{
    const uint8_t *q = &queue[idx * 3];
    return (uint32_t)q[0] | ((uint32_t)q[1] << 8) | ((uint32_t)q[2] << 16);
}

static void print_board(const uint8_t p[9])
{
    for (int i = 0; i < 9; i++) {
        if (p[i] == 0) printf(" _");
        else           printf(" %d", p[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    static const uint8_t goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    static const int dr[4] = {-1, 1, 0, 0};
    static const int dc[4] = {0, 0, -1, 1};

    uint32_t count[MAX_DIST] = {0};
    uint32_t head = 0, tail = 0;
    int max_d = 0;

    memset(dist, UNVISITED, sizeof dist);

    uint32_t g = encode(goal);
    dist[g] = 0;
    q_put(tail++, g);

    /* 완성 상태에서 거꾸로 BFS */
    while (head < tail) {
        uint32_t r = q_get(head++);
        uint8_t d = dist[r];
        uint8_t p[9];

        count[d]++;
        if (d > max_d) max_d = d;

        decode(r, p);

        int z = 0;
        while (p[z] != 0) z++;          /* 빈칸 위치 */
        int row = z / 3, col = z % 3;

        for (int k = 0; k < 4; k++) {
            int nr = row + dr[k], nc = col + dc[k];
            if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
            int nz = nr * 3 + nc;

            /* 빈칸과 옆 조각 교환 */
            p[z] = p[nz];
            p[nz] = 0;

            uint32_t nrk = encode(p);
            if (dist[nrk] == UNVISITED) {
                dist[nrk] = (uint8_t)(d + 1);
                if (tail >= N_REACH) {   /* 이론상 일어나지 않음 */
                    fprintf(stderr, "queue overflow\n");
                    return 1;
                }
                q_put(tail++, nrk);
            }

            /* 원래대로 되돌리기 */
            p[nz] = p[z];
            p[z] = 0;
        }
    }

    /* 거리별 배치 수 표 */
    printf("거리 | 배치 수 | 누적\n");
    printf("-----+---------+--------\n");
    uint32_t total = 0;
    for (int d = 0; d <= max_d; d++) {
        total += count[d];
        printf("%4d | %7u | %6u\n", d, count[d], total);
    }
    printf("\n도달 가능한 배치: %u개\n", total);
    printf("최대 거리(가장 많이 움직여야 풀리는 배치): %d수\n\n", max_d);

    /* 가장 먼 배치 출력 */
    printf("거리 %d인 배치:\n", max_d);
    for (uint32_t i = 0; i < N_PERM; i++) {
        if (dist[i] == max_d) {
            uint8_t p[9];
            decode(i, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("메모리: dist %zu B + queue %zu B = %zu B\n",
           sizeof dist, sizeof queue, sizeof dist + sizeof queue);
    return 0;
}
```

## 코드 설명

- `encode` / `decode`: 배치와 정수 순위를 서로 바꿉니다. 각 자리에서 "자기 뒤에 있는 더 작은 수의 개수"에 남은 자리 수의 팩토리얼을 곱해 더하는 방식입니다. n = 9라서 O(n²)이어도 충분히 빠릅니다.
- `dist`: `0xFF`면 미방문, 그 외 값은 완성 상태로부터의 거리입니다. 방문 표시와 거리 기록이 동시에 됩니다.
- `queue`: 상태 하나를 3바이트 리틀 엔디언으로 저장합니다. `head`는 꺼낼 위치, `tail`은 넣을 위치입니다.
- 이동: 빈칸을 상하좌우로 옮기는 것은 "빈칸과 이웃 조각을 맞바꾸는 것"과 같으므로, 맞바꾼 뒤 순위를 구하고, 처음 보는 배치면 거리 + 1을 기록해 대기열에 넣습니다. 확인이 끝나면 다시 되돌려 다음 방향을 봅니다.
- 거리별 개수는 대기열에서 꺼낼 때 세었습니다. BFS 특성상 꺼내는 순서가 거리 순서라서 그대로 표가 됩니다.
- 큰 배열은 모두 `static`으로 잡았습니다. 지역 변수로 잡으면 스택 크기(보통 1~8MB, 환경에 따라 더 작음)를 넘을 수 있습니다.

## 예상 출력

8-퍼즐의 거리 분포는 잘 알려져 있어서, 완성 상태가 `1 2 3 / 4 5 6 / 7 8 _`일 때 다음과 같이 나와야 합니다.

```
거리 | 배치 수 | 누적
-----+---------+--------
   0 |       1 |      1
   1 |       2 |      3
   2 |       4 |      7
   3 |       8 |     15
   4 |      16 |     31
   5 |      20 |     51
   6 |      39 |     90
   7 |      62 |    152
   8 |     116 |    268
   9 |     152 |    420
  10 |     286 |    706
  11 |     396 |   1102
  12 |     748 |   1850
  13 |    1024 |   2874
  14 |    1893 |   4767
  15 |    2512 |   7279
  16 |    4485 |  11764
  17 |    5638 |  17402
  18 |    9529 |  26931
  19 |   10878 |  37809
  20 |   16993 |  54802
  21 |   17110 |  71912
  22 |   23952 |  95864
  23 |   20224 | 116088
  24 |   24047 | 140135
  25 |   15578 | 155713
  26 |   14560 | 170273
  27 |    6274 | 176547
  28 |    3910 | 180457
  29 |     760 | 181217
  30 |     221 | 181438
  31 |       2 | 181440

도달 가능한 배치: 181440개
최대 거리(가장 많이 움직여야 풀리는 배치): 31수

거리 31인 배치:
 6 4 7
 8 5 _
 3 2 1

 8 6 7
 2 5 4
 3 _ 1

메모리: dist 362880 B + queue 544320 B = 907200 B
```

즉 가장 어려운 배치는 2개이고, 둘 다 최소 31번 움직여야 풀립니다. 두 배치가 출력되는 순서는 순위 값 순서라서 위와 다를 수 있습니다.

## 참고

- 도달 가능한 배치가 181,440개(9!/2)로 끝나는 것은 정상입니다. 나머지 절반은 홀짝성이 달라서 완성 상태로 절대 갈 수 없는 배치입니다.
- 메모리를 더 줄이고 싶다면, 대기열 없이 `dist`만으로 "거리 d인 상태를 전부 훑어서 거리 d+1을 채우는" 층별 탐색을 하면 362,880바이트만으로도 됩니다. 대신 31번 전체 배열을 훑으므로 조금 느려집니다. 또는 도달 가능한 절반만 순위를 매기는 방식(9!/2 범위 순위)을 쓰면 `dist`도 181,440바이트로 줄일 수 있습니다.
