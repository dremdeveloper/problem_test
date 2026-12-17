8-퍼즐의 모든 배치를 완성 상태에서 거꾸로 BFS로 훑어서, 거리별 배치 수와 가장 먼 배치를 구하는 C 코드입니다. 1MB 제한을 지키려면 메모리를 어떻게 잡느냐가 핵심이라 그 부분부터 설명하겠습니다.

## 메모리 설계

**1. 배치를 번호로 바꾸기 (순열 순위, Lehmer code)**

빈칸을 0으로 두면 배치 하나는 0~8의 순열입니다. 순열은 모두 9! = 362,880개이므로, 각 순열을 0 ~ 362,879 사이의 정수 하나로 바꾸면(순위 매기기, ranking) 해시 테이블 없이 배열 인덱스로 바로 쓸 수 있습니다.

**2. 방문 기록과 거리를 1바이트 배열 하나로 합치기**

`dist[362880]`을 `uint8_t`로 두고 `0xFF`를 "아직 방문 안 함"으로 씁니다. 최대 거리가 31이라 1바이트로 충분하고, 방문 여부를 따로 저장할 필요가 없습니다.
→ 362,880바이트

**3. 대기열은 3바이트씩 담고, 크기는 9!/2로 잡기**

- 8-퍼즐은 패리티 때문에 완성 상태에서 도달 가능한 배치가 정확히 절반, 즉 9!/2 = 181,440개입니다. BFS에서는 각 배치가 대기열에 딱 한 번만 들어가므로, 대기열 칸은 181,440개면 넘칠 일이 없습니다.
- 순위 값의 최대는 362,879로 2^19보다 작으니 3바이트(24비트)면 담을 수 있습니다. `uint32_t`(4바이트)로 담으면 181,440 × 4 = 725,760바이트가 되어 `dist`와 합쳐 1MB를 넘습니다.
- 181,440 × 3 = 544,320바이트

**합계:** 362,880 + 544,320 = **907,200바이트 (약 886KB)** 로 1MB(1,048,576바이트) 안에 들어갑니다. 그 밖의 변수는 지역 변수 몇 개뿐입니다.

## 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define N          9
#define TOTAL      362880   /* 9!  : 모든 순열 수            */
#define REACHABLE  181440   /* 9!/2: 완성 상태에서 도달 가능 */
#define UNVISITED  0xFF
#define MAX_DEPTH  64

/* 방문 기록 + 거리 (1바이트, 0xFF = 미방문) */
static uint8_t dist[TOTAL];
/* 탐색 대기열: 순위 값을 3바이트씩 저장 */
static uint8_t queue[REACHABLE * 3];

static const uint32_t fact[N] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320};

/* 순열 -> 순위 (0 ~ 9!-1) */
static uint32_t rank_perm(const uint8_t *p)
{
    uint32_t r = 0;
    for (int i = 0; i < N; i++) {
        uint32_t smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * fact[N - 1 - i];
    }
    return r;
}

/* 순위 -> 순열 */
static void unrank_perm(uint32_t r, uint8_t *p)
{
    int used[N] = {0};
    for (int i = 0; i < N; i++) {
        uint32_t f = fact[N - 1 - i];
        uint32_t k = r / f;
        r %= f;
        for (int v = 0; v < N; v++) {
            if (used[v]) continue;
            if (k == 0) { p[i] = (uint8_t)v; used[v] = 1; break; }
            k--;
        }
    }
}

/* 대기열 idx번째 칸에 순위 값 저장 (3바이트) */
static void q_put(uint32_t idx, uint32_t r)
{
    queue[idx * 3]     = (uint8_t)(r & 0xFF);
    queue[idx * 3 + 1] = (uint8_t)((r >> 8) & 0xFF);
    queue[idx * 3 + 2] = (uint8_t)((r >> 16) & 0xFF);
}

/* 대기열 idx번째 칸의 순위 값 읽기 */
static uint32_t q_get(uint32_t idx)
{
    return (uint32_t)queue[idx * 3]
         | ((uint32_t)queue[idx * 3 + 1] << 8)
         | ((uint32_t)queue[idx * 3 + 2] << 16);
}

static void print_board(const uint8_t *p)
{
    for (int r = 0; r < 3; r++) {
        printf("    ");
        for (int c = 0; c < 3; c++) {
            uint8_t v = p[r * 3 + c];
            if (v == 0) printf(" _");
            else        printf(" %d", v);
        }
        printf("\n");
    }
}

int main(void)
{
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    uint32_t count[MAX_DEPTH] = {0};
    uint32_t head = 0, tail = 0;
    int max_d = 0;

    memset(dist, UNVISITED, sizeof dist);

    /* 완성 배치: 1 2 3 / 4 5 6 / 7 8 _ */
    uint8_t goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    uint32_t g = rank_perm(goal);
    dist[g] = 0;
    q_put(tail++, g);
    count[0] = 1;

    while (head < tail) {
        uint32_t cur = q_get(head++);
        uint8_t p[N];
        unrank_perm(cur, p);

        int z = 0;
        while (p[z] != 0) z++;          /* 빈칸 위치 */
        int zr = z / 3, zc = z % 3;
        uint8_t nd = (uint8_t)(dist[cur] + 1);

        for (int k = 0; k < 4; k++) {
            int nr = zr + dr[k], nc = zc + dc[k];
            if (nr < 0 || nr >= 3 || nc < 0 || nc >= 3) continue;
            int nz = nr * 3 + nc;

            /* 빈칸과 이웃 조각 교환 */
            p[z] = p[nz]; p[nz] = 0;
            uint32_t nxt = rank_perm(p);
            if (dist[nxt] == UNVISITED) {
                if (tail >= REACHABLE) {
                    fprintf(stderr, "queue overflow\n");
                    return 1;
                }
                dist[nxt] = nd;
                q_put(tail++, nxt);
                count[nd]++;
                if (nd > max_d) max_d = nd;
            }
            /* 원래대로 되돌리기 */
            p[nz] = p[z]; p[z] = 0;
        }
    }

    /* 거리별 배치 수 표 */
    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int d = 0; d <= max_d; d++)
        printf("%4d | %7u\n", d, count[d]);
    printf("-----+---------\n");
    printf("합계 | %7u\n\n", tail);

    /* 가장 먼 배치 출력 */
    printf("최대 거리: %d (배치 %u개)\n", max_d, count[max_d]);
    for (uint32_t r = 0; r < TOTAL; r++) {
        if (dist[r] == max_d) {
            uint8_t p[N];
            unrank_perm(r, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("사용 메모리: dist %zu B + queue %zu B = %zu B\n",
           sizeof dist, sizeof queue, sizeof dist + sizeof queue);
    return 0;
}
```

컴파일과 실행은 다음과 같습니다.

```
gcc -O2 -o puzzle8 puzzle8.c
./puzzle8
```

## 예상 결과

8-퍼즐의 거리 분포는 잘 알려진 값이라, 정상 동작하면 아래처럼 나와야 합니다.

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
합계 |  181440

최대 거리: 31 (배치 2개)
     6 4 7
     8 5 _
     3 2 1

     8 6 7
     2 5 4
     3 _ 1

사용 메모리: dist 362880 B + queue 544320 B = 907200 B
```

- 합계가 181,440(= 9!/2)이면 도달 가능한 배치를 빠짐없이 훑은 것입니다.
- 가장 많이 움직여야 하는 배치는 31수짜리 2개입니다.

## 참고: 더 줄이고 싶다면

대기열 자체를 없애는 방법도 있습니다. 거리 d인 배치를 `dist` 배열 전체를 훑어서 찾고, 그 이웃 중 미방문인 것에 d+1을 적는 일을 d = 0, 1, 2, …로 반복하면 됩니다. 배열을 32번 정도 훑게 되어 조금 느려지지만, 메모리는 `dist` 배열 362,880바이트만 씁니다. 다만 질문에서 대기열을 쓰는 일반적인 BFS를 원하셨으니, 위 코드는 3바이트 대기열 방식으로 작성했습니다.
