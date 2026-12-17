좋은 주제입니다. 8-퍼즐의 모든 배치를 완성 상태에서 거꾸로 BFS로 훑으면, 각 배치까지의 최소 이동 횟수가 한 번에 다 나옵니다. 메모리 1MB 제한을 지키는 게 핵심이라 그 부분부터 설계하고 코드를 드리겠습니다.

## 1. 메모리 설계

### 배치를 정수 하나로 바꾸기 (순열 순위)

8-퍼즐 배치는 0~8(0은 빈칸) 아홉 숫자의 순열입니다. 순열은 모두 9! = 362,880개이고, 각 순열을 0 ~ 362,879 사이의 정수 하나로 바꿀 수 있습니다(레머 코드 / 팩토리얼 진법 순위). 이렇게 하면 배치를 문자열이나 구조체로 들고 다닐 필요 없이 배열의 인덱스로 바로 씁니다.

참고로 9!개 순열 중 실제로 완성 상태에서 도달할 수 있는 건 절반인 181,440개입니다(순열의 홀짝성 때문에 나머지 절반은 절대 풀리지 않습니다).

### 방문 기록 + 거리 저장: 한 배열로 합치기

- `unsigned char dist[362880]` 하나만 둡니다.
- 아직 방문하지 않은 배치는 `0xFF`, 방문한 배치는 거리(0~31)를 저장합니다.
- 거리가 255를 넘을 일이 없으니 1바이트면 충분하고, 방문 여부도 이 값으로 같이 판단합니다.
- 크기: 362,880바이트

### 탐색 대기열: 3바이트로 압축

- 대기열에 들어가는 배치는 도달 가능한 배치 수, 즉 최대 181,440개입니다.
- 순위 값은 최대 362,879라 19비트면 들어갑니다. `int`(4바이트)로 저장하면 725,760바이트라서 `dist`와 합치면 1,088,640바이트로 1MB(1,048,576바이트)를 넘습니다.
- 그래서 순위 하나를 3바이트로 쪼개서 저장합니다.
- 크기: 181,440 × 3 = 544,320바이트

### 합계

| 용도 | 크기 |
|---|---|
| 방문 기록 + 거리 (`dist`) | 362,880 바이트 |
| 탐색 대기열 (`queue`) | 544,320 바이트 |
| 합계 | 907,200 바이트 (약 886KB) |

1MB(1,048,576바이트) 안에 들어갑니다. 거리별 개수를 세는 배열 같은 건 수백 바이트 수준이라 무시해도 됩니다.

## 2. 전체 코드

```c
#include <stdio.h>
#include <string.h>

#define N         9          /* 칸 수 */
#define TOTAL     362880     /* 9! : 모든 순열 수 */
#define REACH     181440     /* 9!/2 : 도달 가능한 배치 수 */
#define UNVISITED 0xFF
#define MAXDIST   64

/* FACT[i] = (8 - i)!  : 순위 계산용 자릿값 */
static const int FACT[N] = {40320, 5040, 720, 120, 24, 6, 2, 1, 1};

/* 방문 기록 + 거리 저장 (0xFF = 미방문) */
static unsigned char dist[TOTAL];

/* 탐색 대기열: 순위 하나를 3바이트로 저장 */
static unsigned char queue[REACH * 3];

static void q_put(int idx, int r)
{
    queue[idx * 3]     = (unsigned char)(r & 0xFF);
    queue[idx * 3 + 1] = (unsigned char)((r >> 8) & 0xFF);
    queue[idx * 3 + 2] = (unsigned char)((r >> 16) & 0xFF);
}

static int q_get(int idx)
{
    return queue[idx * 3]
         | (queue[idx * 3 + 1] << 8)
         | (queue[idx * 3 + 2] << 16);
}

/* 배치(순열) -> 순위 */
static int rank_of(const unsigned char *p)
{
    int r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * FACT[i];
    }
    return r;
}

/* 순위 -> 배치(순열) */
static void unrank(int r, unsigned char *p)
{
    unsigned char avail[N];
    int n = N;
    for (int i = 0; i < N; i++) avail[i] = (unsigned char)i;

    for (int i = 0; i < N; i++) {
        int d = r / FACT[i];
        r %= FACT[i];
        p[i] = avail[d];
        for (int k = d; k < n - 1; k++) avail[k] = avail[k + 1];
        n--;
    }
}

static void print_board(const unsigned char *p)
{
    for (int i = 0; i < N; i++) {
        if (p[i] == 0) printf(" _");
        else           printf(" %d", p[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    /* 상, 하, 좌, 우 */
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    unsigned char p[N];
    long count[MAXDIST] = {0};
    int head = 0, tail = 0;

    memset(dist, UNVISITED, sizeof(dist));

    /* 완성 배치: 1 2 3 / 4 5 6 / 7 8 _  (0 = 빈칸) */
    unsigned char goal[N] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
    int g = rank_of(goal);
    dist[g] = 0;
    q_put(tail++, g);

    /* 너비 우선 탐색 */
    while (head < tail) {
        int r = q_get(head++);
        int d = dist[r];
        unrank(r, p);

        int b = 0;                       /* 빈칸 위치 */
        while (p[b] != 0) b++;
        int br = b / 3, bc = b % 3;

        for (int k = 0; k < 4; k++) {
            int nr = br + dr[k], nc = bc + dc[k];
            if (nr < 0 || nr >= 3 || nc < 0 || nc >= 3) continue;
            int nb = nr * 3 + nc;

            /* 빈칸과 옆 조각 교환 */
            p[b] = p[nb]; p[nb] = 0;
            int nxt = rank_of(p);
            if (dist[nxt] == UNVISITED) {
                dist[nxt] = (unsigned char)(d + 1);
                q_put(tail++, nxt);
            }
            /* 원래대로 되돌리기 */
            p[nb] = p[b]; p[b] = 0;
        }
    }

    /* 거리별 배치 수 집계 */
    int maxd = 0;
    long reached = 0;
    for (int r = 0; r < TOTAL; r++) {
        if (dist[r] == UNVISITED) continue;
        count[dist[r]]++;
        reached++;
        if (dist[r] > maxd) maxd = dist[r];
    }

    printf("거리  배치 수\n");
    printf("----  --------\n");
    for (int d = 0; d <= maxd; d++)
        printf("%4d  %8ld\n", d, count[d]);
    printf("----  --------\n");
    printf("합계  %8ld\n\n", reached);

    /* 가장 먼 배치 출력 */
    printf("가장 많이 움직여야 하는 거리: %d수 (%ld개)\n\n", maxd, count[maxd]);
    for (int r = 0; r < TOTAL; r++) {
        if (dist[r] == maxd) {
            unrank(r, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("메모리 사용량: dist %zu + queue %zu = %zu 바이트\n",
           sizeof(dist), sizeof(queue), sizeof(dist) + sizeof(queue));
    return 0;
}
```

## 3. 코드 흐름 설명

1. **초기화**: `dist`를 전부 `0xFF`(미방문)로 채우고, 완성 배치의 순위를 구해 거리 0으로 표시한 뒤 대기열에 넣습니다.
2. **BFS**: 대기열에서 순위를 하나 꺼내 배치로 되돌리고(`unrank`), 빈칸을 상하좌우로 움직여 만든 새 배치의 순위를 구합니다(`rank_of`). 처음 보는 배치면 거리를 `현재 거리 + 1`로 적고 대기열에 넣습니다.
3. **집계**: 탐색이 끝나면 `dist` 배열을 한 바퀴 돌면서 거리별 개수를 세고 최댓값을 찾습니다.
4. **출력**: 거리별 표를 찍고, 최대 거리를 가진 배치를 다시 `dist` 배열에서 찾아 3×3 모양으로 출력합니다.

BFS는 완성 상태에서 거꾸로 퍼져 나가지만, 8-퍼즐의 이동은 되돌릴 수 있으므로(빈칸을 다시 반대로 옮기면 원래 배치) "완성 상태에서 X까지의 거리"가 곧 "X를 푸는 데 필요한 최소 이동 수"가 됩니다.

대기열은 원형 큐로 만들 필요가 없습니다. 각 배치는 한 번만 들어가고, 도달 가능한 배치가 정확히 181,440개라서 크기를 딱 그만큼 잡아 두면 넘칠 일이 없습니다.

## 4. 예상 결과

이 문제는 잘 알려진 결과가 있어서, 제대로 돌면 다음과 같이 나와야 합니다.

- 도달 가능한 배치: 181,440개
- 가장 먼 거리: **31수**
- 31수짜리 배치는 **2개**입니다.

```
 8 6 7        6 4 7
 2 5 4        8 5 _
 3 _ 1        3 2 1
```

거리별 개수는 대략 이런 분포입니다(알려진 값 기준).

| 거리 | 배치 수 | 거리 | 배치 수 |
|---|---|---|---|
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

합계가 181,440이 나오는지, 최대 거리가 31인지 확인하면 코드가 맞게 돌았는지 바로 검증할 수 있습니다.

## 5. 더 줄이고 싶다면

- **대기열 없이 하기**: `dist` 배열만 두고, 거리 d인 배치를 배열 전체를 훑어서 찾아 확장하는 방식(층별 스캔)으로 바꾸면 대기열 544KB가 통째로 사라집니다. 대신 32번 정도 배열 전체를 훑어야 해서 조금 느려집니다.
- **도달 가능한 절반만 인덱싱**: 레머 코드 순위를 2로 나누면 같은 홀짝성의 순열끼리는 겹치지 않아서 181,440칸짜리 배열로 줄일 수 있습니다. 다만 순위에서 배치로 되돌릴 때 홀짝성으로 마지막 두 칸 순서를 정해 줘야 해서 코드가 조금 복잡해집니다.

지금 코드는 1MB 조건을 여유 있게 지키면서도 구조가 단순한 쪽을 택했습니다.

컴파일은 이렇게 하면 됩니다.

```
gcc -O2 -std=c99 -o puzzle8 puzzle8.c
./puzzle8
```
