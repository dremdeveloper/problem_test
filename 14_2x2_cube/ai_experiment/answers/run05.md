# 2×2 루빅스 큐브 신의 수 구하기 (C, 너비 우선 탐색)

## 1. 상태를 어떻게 셀 것인가

2×2 큐브에는 가운데 조각이 없어서 큐브 전체를 통째로 돌린 배치끼리 구분이 안 됩니다. 그래서 **코너 하나(DBL, 아래-뒤-왼쪽)를 고정**하고, 그 코너를 건드리지 않는 면 **U(윗면), R(오른면), F(앞면)** 만 돌린다고 생각합니다. 이렇게 하면 몸통 회전으로 생기는 중복이 사라집니다.

남은 코너 7개의 상태는 다음과 같습니다.

- 위치(순열): 7! = 5,040가지
- 방향: 코너마다 3가지인데, 방향 합이 항상 3의 배수여야 하므로 앞 6개만 자유 → 3^6 = 729가지

따라서 전체 상태 수는 5,040 × 729 = **3,674,160** 입니다. 탐색이 끝났을 때 방문한 상태 수가 정확히 이 값과 같은지 확인합니다.

## 2. 상태 번호 매기기

- 순열 번호: 7개 코너 순열의 레머 코드(Lehmer code) → 0 ~ 5,039
- 방향 번호: 앞 6개 코너 방향을 3진수로 읽은 값 → 0 ~ 728 (7번째는 합으로 결정)
- 상태 번호 = 순열 번호 × 729 + 방향 번호 → 0 ~ 3,674,159

맞춰진 상태는 순열 번호 0, 방향 번호 0 이므로 상태 번호 0입니다.

순열과 방향은 서로 독립적으로 바뀌므로, 돌리기마다 **순열 이동표(5,040 × 9)** 와 **방향 이동표(729 × 9)** 를 미리 만들어 두면 탐색 중에는 표만 찾아보면 됩니다.

## 3. 메모리 계산

- 거리 배열 `dist`: 상태마다 1바이트, 아직 방문하지 않았으면 0xFF
  → 방문 기록과 거리를 한 배열로 같이 처리합니다.
  → 3,674,160 바이트 ≈ 3.50 MiB (4,000,000 바이트 기준으로도, 4 MiB = 4,194,304 바이트 기준으로도 4MB 이하)
- 별도의 visited 배열은 없습니다.
- 대기열(큐)은 `uint32_t` × 3,674,160 ≈ 14.7MB인데, 조건상 세지 않습니다.
- 이동표는 약 90KB + 13KB로, 방문 기록·거리와는 별개입니다.

## 4. 두 가지 세기 방식

- **90도만 한 번(QTM, quarter-turn metric)**: U, U', R, R', F, F' → 6가지
- **180도도 한 번(HTM, half-turn metric)**: 위 6가지 + U2, R2, F2 → 9가지

같은 거리 배열을 두 번 초기화해서 탐색을 두 번 돌립니다.

## 5. 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define N_PERM   5040                 /* 7! */
#define N_ORI    729                  /* 3^6 */
#define N_STATE  (N_PERM * N_ORI)     /* 3,674,160 */
#define UNVISITED 0xFF

/*
 * 코너 위치 번호 (DBL을 마지막 7번으로 두고 고정)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DRB 7:DBL
 *
 * cp[i] : i번 자리에 오게 되는 코너 번호
 * co[i] : i번 자리 코너의 비틀림(0, 1, 2)
 */
typedef struct {
    int cp[8];
    int co[8];
} Cube;

/* 기본 돌리기 U, R, F (시계 방향 90도). DBL(7번)은 셋 다 건드리지 않습니다. */
static const Cube BASE[3] = {
    /* U */ { {3, 0, 1, 2, 4, 5, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0} },
    /* R */ { {4, 1, 2, 0, 6, 5, 3, 7}, {2, 0, 0, 1, 1, 0, 2, 0} },
    /* F */ { {1, 5, 2, 3, 0, 4, 6, 7}, {1, 2, 0, 0, 2, 1, 0, 0} },
};

/* moves[f*3 + k] : 면 f를 (k+1)번 90도 돌린 것. k=0: 90도, k=1: 180도, k=2: 270도(반시계 90도) */
static Cube moves[9];
static const char *MOVE_NAME[9] = { "U", "U2", "U'", "R", "R2", "R'", "F", "F2", "F'" };

static uint16_t permMove[N_PERM][9];
static uint16_t oriMove[N_ORI][9];

/* 방문 기록 + 거리 : 상태당 1바이트, 총 3,674,160 바이트 */
static uint8_t dist[N_STATE];

/* 상태 a에 돌리기 b를 적용한 결과 */
static Cube multiply(const Cube *a, const Cube *b)
{
    Cube r;
    for (int i = 0; i < 8; i++) {
        r.cp[i] = a->cp[b->cp[i]];
        r.co[i] = (a->co[b->cp[i]] + b->co[i]) % 3;
    }
    return r;
}

/* 7개 코너 순열 -> 0 ~ 5039 */
static int permToIndex(const int p[8])
{
    int idx = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        idx = idx * (7 - i) + smaller;
    }
    return idx;
}

/* 0 ~ 5039 -> 7개 코너 순열 (8번째 자리는 DBL 고정) */
static void indexToPerm(int idx, int p[8])
{
    int code[7];
    int used[7] = {0};

    for (int i = 6; i >= 0; i--) {
        code[i] = idx % (7 - i);
        idx /= (7 - i);
    }
    for (int i = 0; i < 7; i++) {
        int c = code[i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (c == 0) { p[i] = v; used[v] = 1; break; }
            c--;
        }
    }
    p[7] = 7;
}

/* 앞 6개 코너 방향 -> 0 ~ 728 */
static int oriToIndex(const int o[8])
{
    int idx = 0;
    for (int i = 0; i < 6; i++)
        idx = idx * 3 + o[i];
    return idx;
}

/* 0 ~ 728 -> 코너 방향 (7번째는 합이 3의 배수가 되도록, 8번째 DBL은 0) */
static void indexToOri(int idx, int o[8])
{
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = idx % 3;
        idx /= 3;
        sum += o[i];
    }
    o[6] = (3 - sum % 3) % 3;
    o[7] = 0;
}

static void buildMoves(void)
{
    for (int f = 0; f < 3; f++) {
        Cube m = BASE[f];
        for (int k = 0; k < 3; k++) {
            moves[f * 3 + k] = m;
            m = multiply(&m, &BASE[f]);
        }
    }
}

static void buildTables(void)
{
    Cube c;

    /* 순열 이동표: 방향은 신경 쓰지 않으므로 0으로 둡니다. */
    for (int p = 0; p < N_PERM; p++) {
        indexToPerm(p, c.cp);
        for (int i = 0; i < 8; i++) c.co[i] = 0;
        for (int m = 0; m < 9; m++) {
            Cube r = multiply(&c, &moves[m]);
            permMove[p][m] = (uint16_t)permToIndex(r.cp);
        }
    }

    /* 방향 이동표: 순열은 맞춰진 상태로 둡니다. */
    for (int o = 0; o < N_ORI; o++) {
        for (int i = 0; i < 8; i++) c.cp[i] = i;
        indexToOri(o, c.co);
        for (int m = 0; m < 9; m++) {
            Cube r = multiply(&c, &moves[m]);
            oriMove[o][m] = (uint16_t)oriToIndex(r.co);
        }
    }
}

/* moveList에 있는 돌리기만 써서 맞춰진 상태(번호 0)부터 너비 우선 탐색 */
static void bfs(const char *title, const int *moveList, int nMoves, uint32_t *queue)
{
    long count[32] = {0};
    uint32_t head = 0, tail = 0;
    int maxDepth = 0;

    memset(dist, UNVISITED, sizeof(dist));

    dist[0] = 0;
    queue[tail++] = 0;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        int p = (int)(s / N_ORI);
        int o = (int)(s % N_ORI);

        count[d]++;
        if (d > maxDepth) maxDepth = d;

        for (int k = 0; k < nMoves; k++) {
            int m = moveList[k];
            uint32_t t = (uint32_t)permMove[p][m] * N_ORI + oriMove[o][m];
            if (dist[t] == UNVISITED) {
                dist[t] = (uint8_t)(d + 1);
                queue[tail++] = t;
            }
        }
    }

    printf("=== %s ===\n", title);
    printf("사용한 돌리기:");
    for (int k = 0; k < nMoves; k++) printf(" %s", MOVE_NAME[moveList[k]]);
    printf("\n");

    long total = 0;
    for (int d = 0; d <= maxDepth; d++) {
        printf("거리 %2d : %9ld\n", d, count[d]);
        total += count[d];
    }
    printf("전체 상태 수 : %ld (%s)\n", total,
           total == N_STATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수 : %d\n\n", maxDepth);
}

int main(void)
{
    uint32_t *queue = malloc(sizeof(uint32_t) * N_STATE);
    if (queue == NULL) {
        fprintf(stderr, "대기열 메모리 할당 실패\n");
        return 1;
    }

    buildMoves();
    buildTables();

    printf("방문 기록 + 거리 배열 크기 : %zu 바이트\n\n", sizeof(dist));

    /* 90도 돌리기만 한 번으로 세기 (QTM) */
    const int qtm[6] = { 0, 2, 3, 5, 6, 8 };          /* U U' R R' F F' */
    bfs("90도 돌리기만 1회 (QTM)", qtm, 6, queue);

    /* 180도 돌리기도 한 번으로 세기 (HTM) */
    const int htm[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 }; /* U U2 U' R R2 R' F F2 F' */
    bfs("180도 돌리기도 1회 (HTM)", htm, 9, queue);

    free(queue);
    return 0;
}
```

컴파일과 실행은 예를 들어 이렇게 합니다.

```
gcc -O2 -std=c99 -o cube2 cube2.c
./cube2
```

## 6. 예상 결과

2×2 큐브의 신의 수는 널리 알려진 값이 있어서, 제대로 돌면 아래와 같이 나와야 합니다.

**90도만 한 번으로 셀 때 (QTM) → 신의 수 14**

| 거리 | 상태 수 |
|---:|---:|
| 0 | 1 |
| 1 | 6 |
| 2 | 27 |
| 3 | 120 |
| 4 | 534 |
| 5 | 2,256 |
| 6 | 8,969 |
| 7 | 33,058 |
| 8 | 114,149 |
| 9 | 360,508 |
| 10 | 930,588 |
| 11 | 1,350,852 |
| 12 | 782,536 |
| 13 | 90,280 |
| 14 | 276 |
| 합계 | 3,674,160 |

**180도도 한 번으로 셀 때 (HTM) → 신의 수 11**

| 거리 | 상태 수 |
|---:|---:|
| 0 | 1 |
| 1 | 9 |
| 2 | 54 |
| 3 | 321 |
| 4 | 1,847 |
| 5 | 9,992 |
| 6 | 50,136 |
| 7 | 227,536 |
| 8 | 870,072 |
| 9 | 1,887,748 |
| 10 | 623,800 |
| 11 | 2,644 |
| 합계 | 3,674,160 |

## 7. 짚고 갈 점

- **코너 하나를 고정하는 이유**: 고정하지 않고 8개 코너 전부를 상태로 잡으면 8! × 3^7 = 88,179,840가지가 되는데, 이는 큐브를 통째로 돌린 24가지 자세가 섞여 있는 수입니다. 3,674,160 = 88,179,840 / 24 이므로, DBL 코너를 고정하고 U, R, F만 돌리는 것이 "전체 상태 수가 정확히 3,674,160"이라는 조건을 맞추는 핵심입니다. (L을 돌리는 것은 R을 돌리고 큐브 전체를 돌린 것과 같으므로 U, R, F만으로 충분합니다.)
- **메모리를 더 줄이고 싶다면**: 거리가 최대 14라서 4비트면 충분합니다. 한 바이트에 상태 두 개를 넣으면 약 1.84MB까지 줄일 수 있습니다. 지금 코드는 1바이트 방식으로도 4MB 조건을 만족하므로 읽기 쉬운 쪽을 택했습니다.
- **대기열 없이 하는 방법**: 거리 배열을 거리 d인 상태를 찾으며 처음부터 끝까지 훑고 d+1을 채우는 식으로 반복하면 대기열 없이도 같은 결과를 얻을 수 있습니다. 이번 조건에서는 대기열을 세지 않으므로 일반적인 큐 방식으로 짰습니다.
