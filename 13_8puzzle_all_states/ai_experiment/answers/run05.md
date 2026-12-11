8-퍼즐 전체 상태 공간을 완성 배치에서 거꾸로 BFS 하는 C 코드를 짜 드리겠습니다. 핵심은 **메모리 1MB 제한**을 어떻게 지키느냐인데, 아래처럼 설계하면 넉넉하게 들어갑니다.

## 설계 아이디어

### 1. 배치를 정수 하나로 바꾸기 (순열 순위, Lehmer code)

빈칸을 0으로 두면 한 배치는 0~8의 순열입니다. 순열은 모두 9! = 362,880개이므로, 각 순열에 0 ~ 362,879 사이의 번호(rank)를 붙이면 배열 인덱스로 바로 쓸 수 있습니다.

- 문자열이나 해시 테이블을 쓰지 않아도 되고
- 방문 기록과 거리를 **배열 하나**로 관리할 수 있습니다.

### 2. 방문 기록 + 거리를 1바이트 배열 하나로 합치기

`dist[rank]`를 `uint8_t`로 두고, 아직 방문하지 않은 상태는 `0xFF`로 표시합니다. 8-퍼즐의 최대 거리는 31 정도라서 1바이트면 충분합니다.

- `dist` 배열: 362,880 바이트 (약 354KB)

### 3. 탐색 대기열은 원형 큐로 작게

큐에 상태 번호(`uint32_t`)를 전부 넣으면 362,880 × 4 = 약 1.4MB라 제한을 넘습니다. 그런데 BFS에서 큐에 동시에 들어 있는 상태는 "현재 거리 층 + 다음 거리 층"뿐입니다. 8-퍼즐에서 가장 큰 층도 2만 몇천 개 수준이라, 두 층을 합쳐도 65,536개를 넘지 않습니다. 그래서 크기 65,536짜리 원형 큐를 씁니다.

- `queue` 배열: 65,536 × 4 = 262,144 바이트 (256KB)

혹시 넘치면 바로 알 수 있도록 오버플로 검사도 넣었습니다.

### 메모리 합계

| 용도 | 크기 |
|---|---|
| 방문 기록 + 거리 (`dist`) | 362,880 B |
| 탐색 대기열 (`queue`) | 262,144 B |
| 거리별 개수 표 등 기타 | 수백 B |
| **합계** | **약 625,000 B (약 610KB)** |

1MB(1,048,576 B) 안에 여유 있게 들어갑니다.

## 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define N_STATES   362880      /* 9! */
#define Q_CAP      65536       /* 원형 큐 크기 (2의 거듭제곱) */
#define Q_MASK     (Q_CAP - 1)
#define UNVISITED  0xFF
#define MAX_DIST   64

static uint8_t  dist[N_STATES];   /* 방문 기록 + 거리 */
static uint32_t queue[Q_CAP];     /* 탐색 대기열 (원형 큐) */

static const uint32_t FACT[10] = {
    1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880
};

/* 순열 -> 번호 (Lehmer code) */
static uint32_t perm_to_rank(const uint8_t p[9])
{
    uint32_t r = 0;
    for (int i = 0; i < 9; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 9; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * FACT[8 - i];
    }
    return r;
}

/* 번호 -> 순열 */
static void rank_to_perm(uint32_t r, uint8_t p[9])
{
    uint8_t avail[9];
    int n = 9;
    for (int i = 0; i < 9; i++) avail[i] = (uint8_t)i;

    for (int i = 0; i < 9; i++) {
        uint32_t f = FACT[8 - i];
        int idx = (int)(r / f);
        r %= f;
        p[i] = avail[idx];
        for (int k = idx; k < n - 1; k++) avail[k] = avail[k + 1];
        n--;
    }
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
    /* 완성 배치: 1 2 3 / 4 5 6 / 7 8 빈칸(0) */
    const uint8_t goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};

    /* 빈칸이 움직일 수 있는 방향: 위, 아래, 왼쪽, 오른쪽 */
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = { 0, 0, -1, 1};

    memset(dist, UNVISITED, sizeof(dist));

    uint32_t head = 0, tail = 0;   /* 계속 증가, 인덱스는 & Q_MASK */
    uint32_t start = perm_to_rank(goal);
    dist[start] = 0;
    queue[tail++ & Q_MASK] = start;

    int max_dist = 0;
    uint32_t max_queue = 1;

    while (head != tail) {
        uint32_t cur = queue[head++ & Q_MASK];
        uint8_t d = dist[cur];
        uint8_t p[9];
        rank_to_perm(cur, p);

        int blank = 0;
        while (p[blank] != 0) blank++;
        int br = blank / 3, bc = blank % 3;

        for (int k = 0; k < 4; k++) {
            int nr = br + dr[k], nc = bc + dc[k];
            if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
            int nb = nr * 3 + nc;

            /* 빈칸과 이웃 조각 교환 */
            p[blank] = p[nb];
            p[nb] = 0;

            uint32_t nxt = perm_to_rank(p);
            if (dist[nxt] == UNVISITED) {
                if (tail - head >= Q_CAP) {
                    fprintf(stderr, "큐가 가득 찼습니다. Q_CAP을 늘려 주세요.\n");
                    return 1;
                }
                dist[nxt] = (uint8_t)(d + 1);
                if (d + 1 > max_dist) max_dist = d + 1;
                queue[tail++ & Q_MASK] = nxt;
                if (tail - head > max_queue) max_queue = tail - head;
            }

            /* 원래대로 되돌리기 */
            p[nb] = p[blank];
            p[blank] = 0;
        }
    }

    /* 거리별 개수 세기 */
    uint32_t count[MAX_DIST] = {0};
    uint32_t reachable = 0;
    for (uint32_t r = 0; r < N_STATES; r++) {
        if (dist[r] != UNVISITED) {
            count[dist[r]]++;
            reachable++;
        }
    }

    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int d = 0; d <= max_dist; d++)
        printf("%4d | %7u\n", d, count[d]);
    printf("-----+---------\n");
    printf("도달 가능한 배치: %u개 (전체 순열 %d개 중)\n", reachable, N_STATES);
    printf("도달 불가능한 배치: %u개\n", N_STATES - reachable);
    printf("큐에 동시에 들어 있던 최대 개수: %u\n\n", max_queue);

    printf("가장 많이 움직여야 하는 거리: %d\n", max_dist);
    printf("해당 배치 (%u개):\n", count[max_dist]);
    for (uint32_t r = 0; r < N_STATES; r++) {
        if (dist[r] == max_dist) {
            uint8_t p[9];
            rank_to_perm(r, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("사용 메모리: dist %zu B + queue %zu B = %zu B\n",
           sizeof(dist), sizeof(queue), sizeof(dist) + sizeof(queue));
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -o puzzle8 puzzle8.c
./puzzle8
```

## 예상 결과

8-퍼즐에서 알려진 결과대로라면 다음과 같이 나와야 합니다.

- 도달 가능한 배치는 **181,440개**로, 전체 순열 362,880개의 정확히 절반입니다. 나머지 절반은 순열의 홀짝성(parity)이 달라서 완성 배치에서 아무리 움직여도 만들 수 없습니다.
- 최대 거리는 **31**이고, 31번 움직여야 풀리는 배치는 **2개**입니다. 완성 배치가 `1 2 3 / 4 5 6 / 7 8 _`일 때 그 두 배치는 다음과 같은 것으로 알려져 있습니다.

```
 8 6 7        6 4 7
 2 5 4        8 5 _
 3 _ 1        3 2 1
```

- 거리별 개수는 거리 20대 중반에서 가장 많아지고(한 층에 2만 개 남짓), 그 뒤로 빠르게 줄어드는 모양입니다.

## 참고: 메모리를 더 줄이고 싶다면

- **거리를 4비트로 압축**: 거리 값 자체는 0~31이라 5비트가 필요하지만, BFS에서는 "거리 mod 3"만 저장해도 층을 구분할 수 있습니다. 2비트(미방문 표시 포함)로 저장하면 `dist`가 약 90KB까지 줄어듭니다. 다만 거리별 개수는 탐색하면서 따로 세어야 합니다.
- **큐 없이 층 단위로 스캔**: 거리 d인 상태를 `dist` 배열 전체에서 찾아 펼치고, 이걸 d = 0, 1, 2, ... 순서로 반복하면 큐가 아예 필요 없습니다. 배열을 31번 훑어야 해서 조금 느리지만, 메모리는 `dist` 배열 하나(354KB)로 끝납니다.

지금 코드만으로도 1MB 제한은 충분히 지키고 있으니, 위 방법은 제한이 더 빡빡할 때 쓰시면 됩니다.
