2×2 큐브 전체를 너비 우선 탐색(BFS)해서 신의 수를 구하는 C 코드를 짜 드리겠습니다. 먼저 상태를 어떻게 세는지 정리한 뒤 코드를 보여 드립니다.

## 1. 상태 수가 왜 3,674,160인가

2×2 큐브에는 코너 조각 8개만 있습니다. 그런데 큐브를 통째로 돌린 배치는 같은 배치로 봐야 하므로, **코너 하나(DBL, 아래-뒤-왼쪽)를 고정**합니다. 그러면 U, R, F 세 면만 돌리면 되고, 이 세 면은 DBL 코너를 건드리지 않습니다.

- 나머지 코너 7개의 위치: 7! = 5,040가지
- 나머지 코너 7개의 방향: 각 3가지지만 방향 합이 3의 배수여야 하므로 마지막 하나는 자동으로 정해짐 → 3^6 = 729가지

5,040 × 729 = **3,674,160**. 그래서 상태 번호를 `위치번호 × 729 + 방향번호`로 매기면 0 ~ 3,674,159 사이에 빈틈 없이 딱 맞게 들어갑니다.

## 2. 메모리 계획 (4MB 이하)

- 방문 기록과 거리를 **배열 하나로 합칩니다.** 상태마다 1바이트(`uint8_t`)를 두고, 0xFF면 "아직 방문 안 함", 그 외 값은 "맞춘 상태로부터의 거리"입니다.
- 3,674,160 바이트 ≈ 3.50MiB이므로 4MB(4,000,000 바이트로 봐도, 4MiB로 봐도) 안에 들어갑니다.
- 탐색 대기열은 세지 않는다고 하셨으니 `uint32_t` 배열(약 14.7MB)로 따로 잡습니다. 모든 상태는 큐에 한 번씩만 들어가므로 크기는 상태 수와 같으면 충분합니다.
- 속도를 위해 "이동 표"(위치번호 5,040개 × 9가지 돌리기, 방향번호 729개 × 9가지 돌리기)를 미리 만들어 둡니다. 합쳐서 약 100KB라서, 혹시 이것까지 세더라도 4MB 안에 들어갑니다.

## 3. 두 가지 세는 방법

- 90도만 한 번으로 세기(QTM): U, U', R, R', F, F' 6가지
- 180도도 한 번으로 세기(HTM): 위 6가지 + U2, R2, F2 = 9가지

이동 표는 9가지를 다 만들어 두고, BFS를 할 때 어떤 이동을 쓸지만 바꿉니다.

## 4. 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NPERM  5040            /* 7! */
#define NORI   729             /* 3^6 */
#define NSTATE (NPERM * NORI)  /* 3,674,160 */
#define UNVISITED 0xFF

/*
 * 코너 번호 (Kociemba 방식)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DBL 7:DRB
 * DBL(6번)은 U, R, F 어느 것에도 움직이지 않으므로 고정 기준으로 쓴다.
 *
 * mv_cp[m][i] : m을 돌린 뒤 i번 자리에 오는 조각이 원래 있던 자리
 * mv_co[m][i] : 그때 더해지는 방향 변화
 */
static const int mv_cp[3][8] = {
    {3, 0, 1, 2, 4, 5, 6, 7},   /* U */
    {4, 1, 2, 0, 7, 5, 6, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6, 7},   /* F */
};
static const int mv_co[3][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0, 0},   /* F */
};

/* DBL(6번)을 뺀 나머지 7개 자리 */
static const int slot[7] = {0, 1, 2, 3, 4, 5, 7};

/* 이동 표: 이동 번호 = 면*3 + (0:90도, 1:180도, 2:270도) */
static uint16_t perm_move[9][NPERM];
static uint16_t ori_move[9][NORI];

/* ---------- 위치(순열) <-> 번호 ---------- */

static int encode_perm(const int cp[8])
{
    int a[7], r = 0;
    for (int k = 0; k < 7; k++) {
        int v = cp[slot[k]];
        a[k] = (v == 7) ? 6 : v;          /* 조각 번호를 0~6으로 압축 */
    }
    for (int i = 0; i < 7; i++) {         /* 레머 코드(Lehmer code) */
        int c = 0;
        for (int j = i + 1; j < 7; j++)
            if (a[j] < a[i]) c++;
        r = r * (7 - i) + c;
    }
    return r;
}

static void decode_perm(int r, int cp[8])
{
    int c[7], used[7] = {0};
    for (int i = 6; i >= 0; i--) {
        c[i] = r % (7 - i);
        r /= (7 - i);
    }
    for (int i = 0; i < 7; i++) {
        int cnt = c[i], v;
        for (v = 0; v < 7; v++) {          /* 아직 안 쓴 것 중 cnt번째로 작은 값 */
            if (used[v]) continue;
            if (cnt == 0) break;
            cnt--;
        }
        used[v] = 1;
        cp[slot[i]] = (v == 6) ? 7 : v;
    }
    cp[6] = 6;
}

/* ---------- 방향 <-> 번호 ---------- */

static int encode_ori(const int co[8])
{
    int r = 0;
    for (int i = 5; i >= 0; i--)          /* 0~5번 자리만 저장, 7번은 합으로 결정 */
        r = r * 3 + co[i];
    return r;
}

static void decode_ori(int r, int co[8])
{
    int s = 0;
    for (int i = 0; i < 6; i++) {
        co[i] = r % 3;
        r /= 3;
        s += co[i];
    }
    co[6] = 0;
    co[7] = (3 - s % 3) % 3;
}

/* ---------- 한 면을 90도 돌리기 ---------- */

static void apply_move(int cp[8], int co[8], int m)
{
    int ncp[8], nco[8];
    for (int i = 0; i < 8; i++) {
        int from = mv_cp[m][i];
        ncp[i] = cp[from];
        nco[i] = (co[from] + mv_co[m][i]) % 3;
    }
    memcpy(cp, ncp, sizeof ncp);
    memcpy(co, nco, sizeof nco);
}

/* 위치와 방향은 서로 독립적으로 바뀌므로 표를 따로 만든다 */
static void build_tables(void)
{
    int cp[8], co[8];

    for (int p = 0; p < NPERM; p++) {
        for (int f = 0; f < 3; f++) {
            decode_perm(p, cp);
            memset(co, 0, sizeof co);
            for (int t = 0; t < 3; t++) {          /* 90, 180, 270도 */
                apply_move(cp, co, f);
                perm_move[f * 3 + t][p] = (uint16_t)encode_perm(cp);
            }
        }
    }

    for (int o = 0; o < NORI; o++) {
        for (int f = 0; f < 3; f++) {
            for (int i = 0; i < 8; i++) cp[i] = i;
            decode_ori(o, co);
            for (int t = 0; t < 3; t++) {
                apply_move(cp, co, f);
                ori_move[f * 3 + t][o] = (uint16_t)encode_ori(co);
            }
        }
    }
}

/* ---------- 너비 우선 탐색 ---------- */

static void bfs(const char *title, const int *moves, int nmoves,
                uint8_t *dist, uint32_t *queue)
{
    long count[32] = {0};
    uint32_t head = 0, tail = 0;
    int maxd = 0;

    memset(dist, UNVISITED, NSTATE);

    uint32_t start = 0;            /* 맞춘 상태: 위치번호 0, 방향번호 0 */
    dist[start] = 0;
    queue[tail++] = start;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        int p = s / NORI;
        int o = s % NORI;

        count[d]++;
        if (d > maxd) maxd = d;

        for (int k = 0; k < nmoves; k++) {
            int m = moves[k];
            uint32_t n = (uint32_t)perm_move[m][p] * NORI + ori_move[m][o];
            if (dist[n] == UNVISITED) {
                dist[n] = (uint8_t)(d + 1);
                queue[tail++] = n;
            }
        }
    }

    printf("=== %s ===\n", title);
    for (int d = 0; d <= maxd; d++)
        printf("거리 %2d : %9ld\n", d, count[d]);
    printf("방문한 상태 수 : %u (%s)\n", tail,
           tail == NSTATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수 : %d\n\n", maxd);
}

int main(void)
{
    uint8_t  *dist  = malloc(NSTATE);                    /* 방문+거리: 약 3.5MB */
    uint32_t *queue = malloc(NSTATE * sizeof(uint32_t)); /* 대기열(메모리 제한 제외) */
    if (!dist || !queue) {
        fprintf(stderr, "메모리 할당 실패\n");
        return 1;
    }

    build_tables();

    /* 이동 번호: U=0,U2=1,U'=2, R=3,R2=4,R'=5, F=6,F2=7,F'=8 */
    const int qtm[6] = {0, 2, 3, 5, 6, 8};
    const int htm[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};

    printf("방문/거리 배열 크기 : %d 바이트 (%.2f MiB)\n\n",
           NSTATE, NSTATE / (1024.0 * 1024.0));

    bfs("90도만 한 번으로 세기 (QTM)", qtm, 6, dist, queue);
    bfs("180도도 한 번으로 세기 (HTM)", htm, 9, dist, queue);

    free(dist);
    free(queue);
    return 0;
}
```

## 5. 예상 결과

알려진 2×2 큐브 결과대로라면 다음과 같이 나와야 합니다.

**90도만 한 번으로 셀 때(QTM): 신의 수 14**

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

**180도도 한 번으로 셀 때(HTM): 신의 수 11**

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

두 표 모두 합이 3,674,160이 됩니다. 프로그램 출력의 "방문한 상태 수"가 이 값과 같고, 거리별 개수가 위 표와 같다면 코너 정의와 번호 매기기가 제대로 된 것입니다.

## 6. 짚어 둘 점

- **DBL 코너 고정이 핵심입니다.** 8개 코너를 모두 움직이게 두면 8! × 3^7 = 88,179,840개가 되어 상태 수도 메모리 조건도 맞지 않습니다. 큐브 전체 회전 24가지를 나눈 값이 바로 3,674,160입니다.
- 위치와 방향은 서로 영향을 주지 않고 따로 바뀌기 때문에 이동 표를 5,040짜리와 729짜리로 나눠 만들 수 있습니다. 상태 번호를 매번 풀었다 묶었다 하지 않아도 되므로 탐색이 1초 안팎으로 끝납니다.
- 메모리를 더 줄이고 싶다면 거리 대신 "거리 % 3"만 2비트로 저장하는 방법도 있습니다(약 0.9MB). 다만 지금 조건에서는 1바이트 배열로도 충분하고 코드가 훨씬 읽기 쉽습니다.
