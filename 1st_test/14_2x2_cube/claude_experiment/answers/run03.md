2×2 큐브의 신의 수를 BFS로 구하는 C 코드를 짜 드리겠습니다. 먼저 설계부터 정리하고 코드를 보여 드리겠습니다.

## 1. 상태 수를 3,674,160으로 맞추는 방법

2×2 큐브에는 가운데 조각이 없어서, 그냥 8개 코너를 다 세면 큐브 전체를 돌려 놓은 것(24가지 방향)이 서로 다른 상태로 잡힙니다. 그래서 **코너 하나(DBL, 아래-뒤-왼쪽)를 고정**하고, 그 코너를 건드리지 않는 면인 **U, R, F 세 면만 돌립니다.** L을 돌리는 것은 R을 돌린 뒤 큐브 전체를 돌린 것과 같으므로 U, R, F만으로 모든 배치를 만들 수 있습니다.

그러면 움직이는 코너는 7개입니다.

- 위치(순열): 7! = 5,040가지
- 방향(비틀림): 각 코너가 3가지인데, 전체 합이 3의 배수여야 하므로 앞의 6개만 자유롭습니다. 3^6 = 729가지

5,040 × 729 = **3,674,160** 이 정확히 전체 상태 수가 됩니다.

상태 번호는 `순열 순위 × 729 + 방향 번호`로 0 ~ 3,674,159 범위에 빈틈없이 매깁니다.

- 순열 순위: 레머 코드(Lehmer code, 각 자리 뒤에 자기보다 작은 수가 몇 개 있는지를 세서 팩토리얼 진법으로 만든 수)로 0 ~ 5039
- 방향 번호: 앞 6개 코너의 방향을 3진수로 읽은 값 0 ~ 728 (7번째는 합이 3의 배수가 되도록 자동으로 정해짐)

## 2. 메모리 4MB 맞추기

방문 기록과 거리를 따로 두지 않고 **한 상태당 4비트(니블) 하나**에 함께 넣습니다.

- 값 15 = 아직 방문 안 함
- 값 0 ~ 14 = 맞춘 상태로부터의 거리

90도 기준 최대 거리가 14, 180도 포함 기준이 11이라 4비트(0 ~ 15)에 들어갑니다. 크기는 3,674,160 / 2 = **1,837,080바이트(약 1.75MB)** 입니다.

참고로 이동표(순열 5040×9, 방향 729×9, `uint16_t`)도 합쳐서 약 100KB라 이것까지 세어도 2MB 안쪽입니다. 대기열은 조건에서 빼라고 하셨으니 `uint32_t` 배열로 상태 수만큼(약 14.7MB) 잡았습니다. 각 상태는 처음 발견될 때 한 번만 들어가므로 이 크기를 넘지 않습니다.

## 3. 두 가지 세는 방식

- 90도만 한 번으로 셈(QTM): U, U', R, R', F, F' 6가지 동작
- 180도도 한 번으로 셈(HTM): 위 6가지에 U2, R2, F2를 더한 9가지 동작

이동표를 9가지 동작 모두에 대해 만들어 두고, BFS를 할 때 쓸 동작 목록만 바꿔서 두 번 돌립니다.

## 4. 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NPERM  5040                 /* 7! */
#define NORI   729                  /* 3^6 */
#define NSTATE (NPERM * NORI)       /* 3,674,160 */
#define UNSEEN 15

/*
 * 코너 번호 (DBL을 7번으로 두고 고정)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DRB 7:DBL(고정)
 * cp[i] = 이 동작 뒤 i번 자리에 오는 코너, co[i] = 그때 더해지는 비틀림
 */
static const int baseCp[3][7] = {
    {3, 0, 1, 2, 4, 5, 6},   /* U */
    {4, 1, 2, 0, 6, 5, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6},   /* F */
};
static const int baseCo[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0},   /* F */
};

typedef struct {
    int cp[7];
    int co[7];
} Cube;

/* 동작 번호: 면*3 + (돌린 횟수-1)  ->  0:U 1:U2 2:U' 3:R 4:R2 5:R' 6:F 7:F2 8:F' */
static Cube moveCube[9];
static uint16_t permMove[NPERM][9];
static uint16_t oriMove[NORI][9];

/* 방문 기록 + 거리: 상태당 4비트 */
static uint8_t dist[(NSTATE + 1) / 2];

static inline int getDist(uint32_t s)
{
    return (dist[s >> 1] >> ((s & 1) * 4)) & 0xF;
}

static inline void setDist(uint32_t s, int d)
{
    int shift = (s & 1) * 4;
    dist[s >> 1] = (uint8_t)((dist[s >> 1] & ~(0xF << shift)) | (d << shift));
}

/* c = a 다음에 b를 적용 */
static Cube multiply(const Cube *a, const Cube *b)
{
    Cube c;
    for (int i = 0; i < 7; i++) {
        c.cp[i] = a->cp[b->cp[i]];
        c.co[i] = (a->co[b->cp[i]] + b->co[i]) % 3;
    }
    return c;
}

/* 7개 순열 -> 0..5039 (레머 코드) */
static int permToRank(const int p[7])
{
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int c = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) c++;
        r = r * (7 - i) + c;
    }
    return r;
}

static void rankToPerm(int r, int p[7])
{
    int digit[7];
    for (int i = 6; i >= 0; i--) {
        digit[i] = r % (7 - i);
        r /= (7 - i);
    }
    int used[7] = {0};
    for (int i = 0; i < 7; i++) {
        int k = digit[i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (k == 0) { p[i] = v; used[v] = 1; break; }
            k--;
        }
    }
}

/* 앞 6개 코너 방향 -> 0..728 */
static int oriToIndex(const int co[7])
{
    int o = 0;
    for (int i = 0; i < 6; i++)
        o = o * 3 + co[i];
    return o;
}

static void indexToOri(int o, int co[7])
{
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        co[i] = o % 3;
        o /= 3;
        sum += co[i];
    }
    co[6] = (3 - sum % 3) % 3;   /* 합이 3의 배수가 되도록 */
}

static void buildTables(void)
{
    for (int f = 0; f < 3; f++) {
        Cube base;
        memcpy(base.cp, baseCp[f], sizeof base.cp);
        memcpy(base.co, baseCo[f], sizeof base.co);
        moveCube[f * 3 + 0] = base;
        moveCube[f * 3 + 1] = multiply(&moveCube[f * 3 + 0], &base);
        moveCube[f * 3 + 2] = multiply(&moveCube[f * 3 + 1], &base);
    }

    for (int r = 0; r < NPERM; r++) {
        int p[7], q[7];
        rankToPerm(r, p);
        for (int m = 0; m < 9; m++) {
            for (int i = 0; i < 7; i++)
                q[i] = p[moveCube[m].cp[i]];
            permMove[r][m] = (uint16_t)permToRank(q);
        }
    }

    for (int o = 0; o < NORI; o++) {
        int co[7], nco[7];
        indexToOri(o, co);
        for (int m = 0; m < 9; m++) {
            for (int i = 0; i < 7; i++)
                nco[i] = (co[moveCube[m].cp[i]] + moveCube[m].co[i]) % 3;
            oriMove[o][m] = (uint16_t)oriToIndex(nco);
        }
    }
}

static void bfs(const char *name, const int *moves, int nmoves)
{
    static uint32_t *queue = NULL;
    if (!queue) {
        queue = malloc(sizeof(uint32_t) * NSTATE);
        if (!queue) { fprintf(stderr, "queue alloc failed\n"); exit(1); }
    }

    long long count[16] = {0};
    memset(dist, 0xFF, sizeof dist);         /* 전부 15 = 미방문 */

    /* 맞춘 상태: 순열 순위 0(항등), 방향 0 -> 상태 번호 0 */
    uint32_t head = 0, tail = 0;
    setDist(0, 0);
    queue[tail++] = 0;
    count[0] = 1;
    int maxDepth = 0;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = getDist(s);
        uint32_t p = s / NORI, o = s % NORI;

        for (int k = 0; k < nmoves; k++) {
            int m = moves[k];
            uint32_t ns = (uint32_t)permMove[p][m] * NORI + oriMove[o][m];
            if (getDist(ns) == UNSEEN) {
                if (d + 1 >= UNSEEN) {
                    fprintf(stderr, "depth overflow\n");
                    exit(1);
                }
                setDist(ns, d + 1);
                queue[tail++] = ns;
                count[d + 1]++;
                if (d + 1 > maxDepth) maxDepth = d + 1;
            }
        }
    }

    printf("=== %s ===\n", name);
    for (int d = 0; d <= maxDepth; d++)
        printf("%2d : %lld\n", d, count[d]);
    printf("total states : %u (%s)\n", tail,
           tail == NSTATE ? "OK, 3,674,160" : "MISMATCH");
    printf("God's number : %d\n\n", maxDepth);
}

int main(void)
{
    buildTables();

    printf("visited+distance memory : %zu bytes\n\n", sizeof dist);

    const int qtm[] = {0, 2, 3, 5, 6, 8};             /* U U' R R' F F' */
    const int htm[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};    /* + U2 R2 F2    */

    bfs("Quarter-turn metric (90도만 1회)", qtm, 6);
    bfs("Half-turn metric (180도도 1회)", htm, 9);

    return 0;
}
```

컴파일은 `gcc -O2 -o cube2 cube2.c` 정도면 되고, 몇 초 안에 끝납니다.

## 5. 나와야 하는 결과

2×2 큐브의 거리 분포는 잘 알려진 값이 있어서, 코드가 맞다면 아래와 같이 나와야 합니다.

**90도만 한 번으로 셀 때(QTM): 신의 수 14**

| 거리 | 상태 수 |
|---|---|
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

**180도도 한 번으로 셀 때(HTM): 신의 수 11**

| 거리 | 상태 수 |
|---|---|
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

두 표 모두 합계가 3,674,160입니다. 거리 1이 QTM은 6, HTM은 9로 나오는지부터 보시면 동작 목록이 제대로 들어갔는지 바로 확인할 수 있습니다.

## 6. 참고 사항

- 대기열 메모리까지 줄이고 싶으시면, 대기열 없이 "거리가 d인 상태를 니블 배열에서 처음부터 끝까지 훑어서 이웃을 d+1로 표시"하는 방식(층별 스캔)으로 바꿀 수 있습니다. 그러면 전체 메모리가 니블 배열 1.75MB와 이동표만 남습니다. 대신 깊이마다 전체를 한 번씩 훑으므로 조금 느려집니다.
- 이동표에서 순열과 방향을 따로 계산할 수 있는 이유는, 동작 후 방향이 "이전 방향 + 동작의 비틀림"으로만 정해지고 이전 순열과는 상관이 없기 때문입니다. 덕분에 상태를 매번 풀었다 다시 묶지 않고 표 두 번 조회로 다음 상태를 구합니다.
