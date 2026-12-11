2×2 큐브의 신의 수를 BFS로 구하는 C 코드를 정리해 드리겠습니다. 먼저 설계에서 중요한 부분 세 가지를 설명하고, 그다음 전체 코드를 드립니다.

## 1. 상태 수를 정확히 3,674,160으로 맞추는 방법

2×2 큐브는 코너 조각 8개로만 이루어져 있습니다. 그대로 세면 8! × 3^7 = 88,179,840가지가 나오는데, 이 값에는 큐브 전체를 손에 들고 돌려서(24가지 방향) 생기는 같은 배치가 중복으로 들어 있습니다.

그래서 **코너 하나(여기서는 DBL, 아래-뒤-왼쪽)를 고정**하고 그 코너를 건드리지 않는 U, R, F 세 면만 돌립니다. 그러면

- 나머지 코너 7개의 위치: 7! = 5,040
- 나머지 코너 7개의 방향: 마지막 하나는 나머지로 결정되므로 3^6 = 729

이렇게 되어 5,040 × 729 = **3,674,160**이 정확히 나옵니다. (88,179,840 / 24 와 같은 값입니다.)

상태 번호는 `순열 번호(0~5039) × 729 + 방향 번호(0~728)` 로 붙이므로 0부터 3,674,159까지 빈틈없이 대응합니다.

## 2. 메모리 4MB 이하로 맞추는 방법

거리 배열 하나로 방문 기록과 거리를 함께 처리합니다.

- 한 상태의 거리를 **4비트(니블)** 에 저장합니다. 최대 거리는 14 이하이므로 0~14로 충분합니다.
- 값 15(0xF)는 "아직 방문하지 않음"으로 씁니다. 그래서 따로 방문 배열이 필요 없습니다.
- 크기: 3,674,160 / 2 = **1,837,080바이트(약 1.75MB)**

여기에 이동 표(순열 5040×9, 방향 729×9, uint16)가 약 100KB 더해져도 2MB가 안 되므로 4MB 조건을 넉넉히 만족합니다. 탐색 대기열(uint32 × 3,674,160 ≈ 14.7MB)은 조건에서 빼기로 했으므로 따로 셉니다.

## 3. 이동 표(move table)

매번 큐브를 풀어서 돌리면 느리므로, 미리 "순열 번호 p에 동작 m을 하면 어떤 순열 번호가 되는가", "방향 번호 o에 동작 m을 하면 어떤 방향 번호가 되는가"를 표로 만들어 둡니다. 코너 방향의 변화는 현재 방향과 동작에만 영향을 받고 현재 순열과는 무관하기 때문에 두 표를 따로 만들 수 있습니다.

동작은 U, U2, U', R, R2, R', F, F2, F' 9개이고,

- **90도만 한 번으로 세는 경우(QTM)**: U, U', R, R', F, F' 6개
- **180도도 한 번으로 세는 경우(HTM)**: 9개 전부

를 써서 BFS를 두 번 돌립니다.

## 전체 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define NPERM   5040              /* 7! */
#define NORI    729               /* 3^6 */
#define NSTATE  (NPERM * NORI)    /* 3,674,160 */
#define NMOVE   9
#define UNVISITED 0xF

/* 코너 위치 번호 (Kociemba 표기)
   0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DBL, 7 DRB
   6번(DBL)은 고정하고 U, R, F만 돌린다. */

/* 각 면을 시계 방향 90도 돌렸을 때: i 위치로 어느 위치의 코너가 오는지(cp),
   그때 방향이 얼마나 바뀌는지(co) */
static const int mvCp[3][8] = {
    {3, 0, 1, 2, 4, 5, 6, 7},   /* U */
    {4, 1, 2, 0, 7, 5, 6, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6, 7},   /* F */
};
static const int mvCo[3][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0, 0},   /* F */
};

/* 고정 코너(6)를 뺀 7개 칸 */
static const int SLOT[7] = {0, 1, 2, 3, 4, 5, 7};

typedef struct {
    int cp[8];
    int co[8];
} Cube;

/* 거리 배열: 상태 하나당 4비트, 0xF = 미방문 */
static uint8_t dist[(NSTATE + 1) / 2];

/* 이동 표 */
static uint16_t permMove[NPERM][NMOVE];
static uint16_t oriMove[NORI][NMOVE];

static inline int getD(uint32_t i)
{
    return (dist[i >> 1] >> ((i & 1) * 4)) & 0xF;
}

static inline void setD(uint32_t i, int d)
{
    int sh = (i & 1) * 4;
    dist[i >> 1] = (uint8_t)((dist[i >> 1] & ~(0xF << sh)) | (d << sh));
}

/* c = a 에 면 f를 시계 방향 90도 한 번 적용 */
static void applyFace(const Cube *a, int f, Cube *c)
{
    for (int i = 0; i < 8; i++) {
        int from = mvCp[f][i];
        c->cp[i] = a->cp[from];
        c->co[i] = (a->co[from] + mvCo[f][i]) % 3;
    }
}

/* ---------- 순열 <-> 번호 (Lehmer 코드) ---------- */
static int permToIndex(const Cube *c)
{
    int a[7];
    for (int k = 0; k < 7; k++) {
        int x = c->cp[SLOT[k]];
        a[k] = (x == 7) ? 6 : x;          /* 0..6 으로 압축 */
    }
    int idx = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (a[j] < a[i]) smaller++;
        idx = idx * (7 - i) + smaller;
    }
    return idx;
}

static void indexToPerm(int idx, Cube *c)
{
    int s[7];
    for (int i = 6; i >= 0; i--) {
        s[i] = idx % (7 - i);
        idx /= (7 - i);
    }
    int used[7] = {0};
    for (int i = 0; i < 7; i++) {
        int cnt = s[i];
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (cnt == 0) {
                used[v] = 1;
                c->cp[SLOT[i]] = (v == 6) ? 7 : v;
                break;
            }
            cnt--;
        }
    }
    c->cp[6] = 6;
}

/* ---------- 방향 <-> 번호 (3진수) ---------- */
static int oriToIndex(const Cube *c)
{
    int idx = 0;
    for (int i = 0; i < 6; i++)
        idx = idx * 3 + c->co[i];
    return idx;
}

static void indexToOri(int idx, Cube *c)
{
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        c->co[i] = idx % 3;
        sum += c->co[i];
        idx /= 3;
    }
    c->co[6] = 0;                         /* 고정 코너 */
    c->co[7] = (3 - sum % 3) % 3;         /* 방향 합이 3의 배수 */
}

static void setIdentity(Cube *c)
{
    for (int i = 0; i < 8; i++) {
        c->cp[i] = i;
        c->co[i] = 0;
    }
}

/* 동작 번호 m = 면*3 + (횟수-1)  : 0 U, 1 U2, 2 U', 3 R, 4 R2, 5 R', 6 F, 7 F2, 8 F' */
static void buildMoveTables(void)
{
    Cube c, t;

    for (int p = 0; p < NPERM; p++) {
        setIdentity(&c);
        indexToPerm(p, &c);
        for (int f = 0; f < 3; f++) {
            Cube cur = c;
            for (int k = 0; k < 3; k++) {
                applyFace(&cur, f, &t);
                cur = t;
                permMove[p][f * 3 + k] = (uint16_t)permToIndex(&cur);
            }
        }
    }

    for (int o = 0; o < NORI; o++) {
        setIdentity(&c);
        indexToOri(o, &c);
        for (int f = 0; f < 3; f++) {
            Cube cur = c;
            for (int k = 0; k < 3; k++) {
                applyFace(&cur, f, &t);
                cur = t;
                oriMove[o][f * 3 + k] = (uint16_t)oriToIndex(&cur);
            }
        }
    }
}

static void bfs(const char *name, const int *moves, int nmoves, uint32_t *queue)
{
    long long count[16] = {0};

    memset(dist, 0xFF, sizeof(dist));     /* 모든 니블 = 0xF (미방문) */

    uint32_t head = 0, tail = 0;
    uint32_t start = 0;                   /* 맞춰진 상태: 순열 0, 방향 0 */
    setD(start, 0);
    count[0] = 1;
    queue[tail++] = start;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = getD(s);
        int p = (int)(s / NORI);
        int o = (int)(s % NORI);

        for (int k = 0; k < nmoves; k++) {
            int m = moves[k];
            uint32_t t = (uint32_t)permMove[p][m] * NORI + oriMove[o][m];
            if (getD(t) == UNVISITED) {
                setD(t, d + 1);
                count[d + 1]++;
                queue[tail++] = t;
            }
        }
    }

    printf("=== %s ===\n", name);
    int maxd = 0;
    long long total = 0;
    for (int d = 0; d < 16; d++) {
        if (count[d] == 0) continue;
        printf("거리 %2d : %10lld\n", d, count[d]);
        total += count[d];
        maxd = d;
    }
    printf("전체 상태 수 : %lld (%s)\n", total,
           total == NSTATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수     : %d\n\n", maxd);
}

int main(void)
{
    buildMoveTables();

    uint32_t *queue = malloc(sizeof(uint32_t) * NSTATE);
    if (!queue) {
        fprintf(stderr, "대기열 메모리 할당 실패\n");
        return 1;
    }

    printf("방문+거리 배열 크기: %zu 바이트 (%.2f MB)\n",
           sizeof(dist), sizeof(dist) / (1024.0 * 1024.0));
    printf("이동 표 크기      : %zu 바이트\n\n",
           sizeof(permMove) + sizeof(oriMove));

    const int qtm[] = {0, 2, 3, 5, 6, 8};             /* U U' R R' F F' */
    const int htm[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};    /* + U2 R2 F2 */

    bfs("90도만 한 번 (QTM)", qtm, 6, queue);
    bfs("180도도 한 번 (HTM)", htm, 9, queue);

    free(queue);
    return 0;
}
```

## 예상 결과

제대로 동작하면 아래와 같은 분포가 나와야 합니다. (2×2 큐브에서 이미 알려진 값입니다.)

**180도도 한 번으로 세는 경우 (HTM) → 신의 수 11**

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

**90도만 한 번으로 세는 경우 (QTM) → 신의 수 14**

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

두 경우 모두 합계가 3,674,160입니다. 거리 1의 값(QTM 6개, HTM 9개)과 전체 합계가 맞는지만 봐도 이동 표와 상태 번호 붙이기가 올바른지 금방 확인할 수 있습니다.

## 참고

- 컴파일: `gcc -O2 -o cube2 cube2.c`
- 대기열도 줄이고 싶다면, 대기열 없이 "거리 d인 상태를 배열에서 전부 훑어서 이웃을 d+1로 표시"하는 층별 스캔 방식으로 바꾸면 추가 메모리 없이 1.75MB 안에서 끝낼 수도 있습니다. 대신 층마다 배열 전체를 훑으므로 조금 느려집니다.
- 거리를 4비트에 담을 수 있는 건 최대 거리가 14라서입니다. 15를 미방문 표시로 쓰므로, 만약 다른 퍼즐에 응용해서 거리가 15 이상 나올 수 있다면 2비트 "거리 mod 3" 기법 등으로 바꿔야 합니다.
