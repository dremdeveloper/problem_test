2×2 큐브 전체 상태를 BFS로 돌려서 신의 수를 구하는 C 코드를 짜 드리겠습니다. 먼저 설계를 설명하고 코드를 보여 드립니다.

## 1. 상태 수를 정확히 3,674,160으로 맞추는 방법

2×2 큐브는 코너 조각 8개로만 이루어져 있습니다. 그대로 세면 8! × 3^7 = 88,179,840 가지인데, 큐브 전체를 공중에서 돌린 것(24가지 방향)은 같은 배치로 봐야 하므로 88,179,840 / 24 = 3,674,160 이 됩니다.

이 "전체 회전 중복"을 없애는 가장 쉬운 방법은 **코너 하나를 고정하는 것**입니다.

- DBL(아래-뒤-왼쪽) 코너를 제자리, 방향 0으로 고정합니다.
- 그러면 이 코너를 건드리지 않는 면인 **U, R, F 세 면만 돌리면 됩니다.** (D, L, B를 돌리는 것은 반대쪽 면을 돌린 뒤 큐브 전체를 돌린 것과 같기 때문입니다.)
- 남은 코너 7개의 위치 배열: 7! = 5,040 가지
- 남은 코너 7개의 방향: 마지막 하나는 "방향 합이 3의 배수" 규칙으로 정해지므로 3^6 = 729 가지
- 합계: 5,040 × 729 = **3,674,160** 으로 정확히 일치합니다.

상태 번호는 `위치번호 × 729 + 방향번호` 로 0 ~ 3,674,159 사이의 정수 하나로 만듭니다. 위치번호는 순열의 사전순 번호(Lehmer code), 방향번호는 코너 6개의 방향을 3진수로 읽은 값입니다.

## 2. 메모리 4MB 이하 맞추기

거리 배열을 `int`로 잡으면 3,674,160 × 4바이트 ≈ 14MB, `char`로 잡아도 약 3.5MB에 방문 배열까지 더하면 아슬아슬합니다.

그래서 **한 상태당 4비트(니블)** 만 씁니다.

- 최대 거리가 14 이하이므로 0~14로 거리를 저장하고, 15(0xF)를 "아직 방문 안 함" 표시로 씁니다.
- 이렇게 하면 방문 기록과 거리 저장이 배열 하나로 해결됩니다.
- 크기: 3,674,160 / 2 = **1,837,080 바이트 (약 1.75MB)**

이동 표(move table)도 위치 5,040 × 3면, 방향 729 × 3면으로 따로 만들어 두는데 합쳐서 약 34KB라 모두 더해도 4MB 안에 넉넉히 들어갑니다. 탐색 대기열(약 14.7MB)은 조건대로 계산에서 뺐습니다.

## 3. 두 가지 세는 방법

- **QTM (90도만 1수)**: U, U', R, R', F, F' 의 6가지 동작
- **HTM (180도도 1수)**: 위 6가지에 U2, R2, F2 를 더한 9가지 동작

코드에서는 한 면을 1번, 2번, 3번 돌린 결과를 차례로 구하고, QTM일 때는 2번 돌린 것(180도)을 건너뜁니다.

## 4. 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define N_PERM  5040                 /* 7! */
#define N_ORI   729                  /* 3^6 */
#define N_STATE (N_PERM * N_ORI)     /* 3,674,160 */

/*
 * 코너 번호 (Kociemba 표기)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DBL 7:DRB
 * 6번(DBL)은 고정. U, R, F는 6번을 건드리지 않음.
 *
 * MOVE_CP[m][i] : 동작 후 i번 자리에 오는 코너가 원래 있던 자리
 * MOVE_CO[m][i] : 그 코너의 방향 변화량
 */
static const int MOVE_CP[3][8] = {
    {3, 0, 1, 2, 4, 5, 6, 7},   /* U */
    {4, 1, 2, 0, 7, 5, 6, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6, 7},   /* F */
};
static const int MOVE_CO[3][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0, 0},   /* F */
};

/* 고정 코너(6)를 뺀 7개 자리 */
static const int POS[7] = {0, 1, 2, 3, 4, 5, 7};
static int fact[8];

/* ---------- 위치(순열) 번호 ---------- */
static int perm_encode(const int cp[8])
{
    int a[7];
    for (int i = 0; i < 7; i++) {
        int c = cp[POS[i]];
        a[i] = (c == 7) ? 6 : c;          /* 7번 코너를 6으로 당겨서 0~6 */
    }
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int cnt = 0;
        for (int j = i + 1; j < 7; j++)
            if (a[j] < a[i]) cnt++;
        r += cnt * fact[6 - i];
    }
    return r;
}

static void perm_decode(int r, int cp[8])
{
    int used[7] = {0}, a[7];
    for (int i = 0; i < 7; i++) {
        int f = fact[6 - i];
        int k = r / f;
        r %= f;
        for (int v = 0; v < 7; v++) {
            if (used[v]) continue;
            if (k == 0) { a[i] = v; used[v] = 1; break; }
            k--;
        }
    }
    for (int i = 0; i < 7; i++)
        cp[POS[i]] = (a[i] == 6) ? 7 : a[i];
    cp[6] = 6;
}

/* ---------- 방향 번호 ---------- */
static int ori_encode(const int co[8])
{
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + co[i];
    return r;
}

static void ori_decode(int r, int co[8])
{
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        co[i] = r % 3;
        r /= 3;
        sum += co[i];
    }
    co[6] = 0;                         /* 고정 코너 */
    co[7] = (3 - sum % 3) % 3;         /* 방향 합이 3의 배수가 되도록 */
}

/* ---------- 이동 표 ---------- */
static uint16_t perm_move[N_PERM][3];
static uint16_t ori_move[N_ORI][3];

static void build_tables(void)
{
    int cp[8], co[8], ncp[8], nco[8];

    for (int p = 0; p < N_PERM; p++) {
        perm_decode(p, cp);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 8; i++) ncp[i] = cp[MOVE_CP[m][i]];
            perm_move[p][m] = (uint16_t)perm_encode(ncp);
        }
    }
    for (int o = 0; o < N_ORI; o++) {
        ori_decode(o, co);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 8; i++)
                nco[i] = (co[MOVE_CP[m][i]] + MOVE_CO[m][i]) % 3;
            ori_move[o][m] = (uint16_t)ori_encode(nco);
        }
    }
}

/* ---------- 4비트 거리 배열 (방문 기록 겸용) ---------- */
#define UNVISITED 0xF
static uint8_t dist[(N_STATE + 1) / 2];   /* 1,837,080 바이트 */

static inline int get_dist(uint32_t i)
{
    return (dist[i >> 1] >> ((i & 1) * 4)) & 0xF;
}

static inline void set_dist(uint32_t i, int v)
{
    int sh = (i & 1) * 4;
    dist[i >> 1] = (uint8_t)((dist[i >> 1] & ~(0xF << sh)) | (v << sh));
}

/* ---------- BFS ---------- */
static uint32_t *queue;

static void bfs(int half_turn_counts)
{
    long count[16] = {0};
    uint32_t head = 0, tail = 0;

    memset(dist, 0xFF, sizeof dist);    /* 전부 UNVISITED */

    /* 맞춰진 상태 = 위치번호 0, 방향번호 0 = 상태 0 */
    set_dist(0, 0);
    queue[tail++] = 0;
    count[0] = 1;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = get_dist(s);
        int p = s / N_ORI, o = s % N_ORI;

        for (int f = 0; f < 3; f++) {          /* U, R, F */
            int pp = p, oo = o;
            for (int k = 1; k <= 3; k++) {     /* 90, 180, 270도 */
                pp = perm_move[pp][f];
                oo = ori_move[oo][f];
                if (k == 2 && !half_turn_counts) continue;   /* QTM이면 180도 제외 */

                uint32_t t = (uint32_t)pp * N_ORI + oo;
                if (get_dist(t) == UNVISITED) {
                    set_dist(t, d + 1);
                    queue[tail++] = t;
                    count[d + 1]++;
                }
            }
        }
    }

    printf("=== %s ===\n", half_turn_counts
           ? "HTM: 90도, 180도 모두 1수"
           : "QTM: 90도만 1수 (180도는 2수)");

    int god = 0;
    for (int d = 0; d < 16; d++) {
        if (count[d] == 0) continue;
        printf("거리 %2d : %9ld\n", d, count[d]);
        god = d;
    }
    printf("전체 상태 수 : %u (%s)\n", tail,
           tail == N_STATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수 : %d\n\n", god);
}

int main(void)
{
    fact[0] = 1;
    for (int i = 1; i < 8; i++) fact[i] = fact[i - 1] * i;

    build_tables();

    queue = malloc(sizeof(uint32_t) * N_STATE);
    if (!queue) { fprintf(stderr, "메모리 부족\n"); return 1; }

    printf("거리+방문 배열 : %zu 바이트\n", sizeof dist);
    printf("이동 표        : %zu 바이트\n\n",
           sizeof perm_move + sizeof ori_move);

    bfs(0);   /* QTM */
    bfs(1);   /* HTM */

    free(queue);
    return 0;
}
```

컴파일과 실행:

```
gcc -O2 -o cube2 cube2.c
./cube2
```

## 5. 나와야 하는 결과

2×2 큐브의 신의 수는 이미 알려져 있는 값이라, 코드가 맞다면 아래와 같이 나와야 합니다.

**QTM (90도만 1수) → 신의 수 14**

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

**HTM (180도도 1수) → 신의 수 11**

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

두 표 모두 합계가 3,674,160 입니다. 거리 1의 개수(QTM 6개, HTM 9개)가 동작 개수와 같은지부터 보면 이동 표가 제대로 만들어졌는지 빠르게 확인할 수 있습니다.

## 6. 참고: 메모리를 더 줄이고 싶다면

지금은 상태당 4비트(약 1.75MB)를 쓰지만, BFS에서는 "거리 mod 3"만 알아도 층을 구분할 수 있어서 상태당 2비트(약 0.88MB)까지 줄일 수 있습니다. 다만 그 경우 최종 거리 분포를 따로 세어 둬야 하고 코드가 조금 복잡해지므로, 4MB 조건에서는 지금처럼 4비트 방식이 읽기 쉽고 충분합니다.
