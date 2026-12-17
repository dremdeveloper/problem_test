# 8-퍼즐 전체 상태 너비 우선 탐색 (메모리 1MB 이하)

## 먼저 메모리 계산부터

8-퍼즐에서 9칸(빈칸 포함)을 늘어놓는 방법은 9! = 362,880가지입니다. 하지만 퍼즐 조각을 밀어서 실제로 갈 수 있는 배치는 그 절반인 **181,440개**뿐입니다. 순열의 짝홀성(parity) 때문에 나머지 절반은 완성 배치에서 아무리 움직여도 닿지 않습니다.

1MB(1,048,576바이트) 제한 안에 넣으려면 자료형을 조금 신경 써야 합니다. 흔히 짜는 방식대로 하면 이렇게 넘칩니다.

| 용도 | 흔한 방식 | 크기 |
|---|---|---|
| 방문 기록 | `bool visited[362880]` | 362,880 B |
| 거리 저장 | `int dist[362880]` | 1,451,520 B |
| 대기열 | `int queue[181440]` | 725,760 B |
| 합계 | | 약 2.5MB (초과) |

그래서 이 코드에서는 세 가지를 바꿨습니다.

1. **배치를 번호 하나로 바꿉니다.** 9칸 배치를 순열 순위(Lehmer code, 순열을 사전순으로 몇 번째인지 나타내는 번호)로 바꾸면 0 ~ 362,879 사이 정수 하나가 됩니다. 배열의 인덱스로 바로 쓸 수 있습니다.
2. **방문 기록과 거리를 한 배열로 합칩니다.** 최대 거리가 31 정도이므로 거리는 1바이트(`uint8_t`)로 충분합니다. 아직 방문하지 않은 배치는 `0xFF`로 표시하면 방문 기록 배열이 따로 필요 없습니다. → 362,880 B
3. **대기열 원소를 3바이트로 저장합니다.** 번호의 최댓값 362,879는 2^19보다 작으므로 3바이트(24비트)면 충분합니다. 각 배치는 대기열에 딱 한 번만 들어가므로 대기열 길이는 181,440이면 됩니다. → 181,440 × 3 = 544,320 B

합계는 362,880 + 544,320 = **907,200바이트(약 886KB)** 로 1MB 안에 들어갑니다.

## 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define N         9
#define TOTAL     362880   /* 9!   : 순열 번호의 전체 범위 */
#define REACH     181440   /* 9!/2 : 실제로 도달 가능한 배치 수 */
#define UNVISITED 0xFF

/* fact[i] = (8 - i)!  순열 번호 계산에 사용 */
static const int fact[N] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

/* 방문 기록 + 거리 저장 (0xFF면 미방문) */
static uint8_t dist[TOTAL];

/* 탐색 대기열: 원소 하나를 3바이트로 저장 */
static uint8_t queue[REACH * 3];
static int head = 0, tail = 0;

/* 배치(0~8의 순열) -> 번호 (0 ~ 362879) */
static int rank_perm(const uint8_t *a)
{
    int r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (a[j] < a[i]) smaller++;
        r += smaller * fact[i];
    }
    return r;
}

/* 번호 -> 배치 */
static void unrank_perm(int r, uint8_t *a)
{
    uint8_t pool[N];
    int n = N;
    for (int i = 0; i < N; i++) pool[i] = (uint8_t)i;

    for (int i = 0; i < N; i++) {
        int idx = r / fact[i];
        r %= fact[i];
        a[i] = pool[idx];
        for (int k = idx; k < n - 1; k++) pool[k] = pool[k + 1];
        n--;
    }
}

static int push(int r)
{
    if (tail >= REACH) return 0;          /* 넘치면 실패 */
    uint8_t *p = &queue[tail * 3];
    p[0] = (uint8_t)(r & 0xFF);
    p[1] = (uint8_t)((r >> 8) & 0xFF);
    p[2] = (uint8_t)((r >> 16) & 0xFF);
    tail++;
    return 1;
}

static int pop(void)
{
    const uint8_t *p = &queue[head * 3];
    head++;
    return p[0] | (p[1] << 8) | (p[2] << 16);
}

static void print_board(const uint8_t *s)
{
    for (int i = 0; i < N; i++) {
        if (s[i] == 0) printf(" _");
        else           printf(" %d", s[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    const uint8_t goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};   /* 0 = 빈칸 */
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    memset(dist, UNVISITED, sizeof dist);

    int g = rank_perm(goal);
    dist[g] = 0;
    push(g);

    /* 완성 배치에서 거꾸로 BFS */
    while (head < tail) {
        int r = pop();
        uint8_t s[N];
        unrank_perm(r, s);

        int b = 0;
        while (s[b] != 0) b++;            /* 빈칸 위치 */
        int br = b / 3, bc = b % 3;

        for (int k = 0; k < 4; k++) {
            int nr = br + dr[k], nc = bc + dc[k];
            if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
            int nb = nr * 3 + nc;

            /* 빈칸과 이웃 조각을 맞바꿈 */
            s[b] = s[nb];
            s[nb] = 0;

            int t = rank_perm(s);
            if (dist[t] == UNVISITED) {
                dist[t] = (uint8_t)(dist[r] + 1);
                if (!push(t)) {
                    fprintf(stderr, "대기열이 넘쳤습니다.\n");
                    return 1;
                }
            }

            /* 원래대로 되돌림 */
            s[nb] = s[b];
            s[b] = 0;
        }
    }

    /* 거리별 개수 세기 */
    int count[256] = {0};
    int maxd = 0;
    long total = 0;
    for (int i = 0; i < TOTAL; i++) {
        if (dist[i] == UNVISITED) continue;
        count[dist[i]]++;
        total++;
        if (dist[i] > maxd) maxd = dist[i];
    }

    printf("거리 | 배치 수\n");
    printf("-----+--------\n");
    for (int d = 0; d <= maxd; d++)
        printf("%4d | %7d\n", d, count[d]);
    printf("-----+--------\n");
    printf("합계 | %7ld\n\n", total);

    printf("가장 많이 움직여야 하는 거리: %d (배치 %d개)\n\n", maxd, count[maxd]);
    for (int i = 0; i < TOTAL; i++) {
        if (dist[i] == maxd) {
            uint8_t s[N];
            unrank_perm(i, s);
            print_board(s);
            printf("\n");
        }
    }

    printf("사용 메모리: dist %zu B + queue %zu B = %zu B\n",
           sizeof dist, sizeof queue, sizeof dist + sizeof queue);
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -o puzzle8 puzzle8.c
./puzzle8
```

## 예상 결과

8-퍼즐의 거리 분포는 널리 알려져 있어서, 제대로 동작하면 아래와 비슷한 결과가 나와야 합니다.

```
거리 | 배치 수
-----+--------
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
-----+--------
합계 |  181440
```

가장 어려운 배치는 31수짜리 2개로, 다음 두 배치입니다(출력 순서는 번호 순이라 다를 수 있습니다).

```
 6 4 7        8 6 7
 8 5 _        2 5 4
 3 2 1        3 _ 1
```

## 코드에서 짚어 둘 점

- **거꾸로 탐색해도 되는 이유**: 8-퍼즐의 이동은 되돌릴 수 있습니다. A에서 B로 한 번에 갈 수 있으면 B에서 A로도 한 번에 갈 수 있습니다. 그래서 "완성 배치에서 X까지의 거리"와 "X에서 완성 배치까지의 거리"가 같고, 완성 배치 하나에서 BFS를 한 번만 돌리면 모든 배치의 최소 이동 횟수가 한꺼번에 나옵니다.
- **방문 표시 시점**: 대기열에 넣는 순간 `dist`를 채웁니다. 꺼낼 때 표시하면 같은 배치가 대기열에 여러 번 들어가서 길이 181,440짜리 대기열이 넘칠 수 있습니다. 넣을 때 표시하면 배치마다 정확히 한 번만 들어가므로 이 크기로 딱 맞습니다.
- **원형 대기열을 쓰지 않은 이유**: 원형으로 만들면 더 작게 잡을 수 있지만, 한 번에 대기열에 쌓이는 최대 개수를 미리 알아야 합니다. 여기서는 "각 배치는 한 번만 들어간다"는 사실만으로 크기가 정해지도록 전체 길이를 잡았습니다. 그래도 1MB 안에 들어갑니다.
- **번호 계산 비용**: `rank_perm`과 `unrank_perm`은 9×9 정도의 반복이라 배치 하나당 수십~수백 번 연산입니다. 18만 개 배치에 이웃 최대 4개씩이므로 전체 실행은 보통 1초도 걸리지 않습니다.
- `dist`와 `queue`를 `static`(전역)으로 둔 이유는 함수 안 지역 변수로 두면 스택에 약 900KB가 잡혀 환경에 따라 스택 오버플로가 날 수 있기 때문입니다.

메모리를 더 줄이고 싶다면 순열 번호를 9!이 아니라 짝홀성이 같은 9!/2개 안에서 매기는 방식으로 바꾸면 `dist` 배열을 절반(181,440 B)으로 줄일 수 있습니다. 다만 번호 계산이 조금 복잡해져서, 1MB 조건만 맞추는 데는 위 코드로 충분합니다.
