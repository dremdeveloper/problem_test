# 2×2 루빅스 큐브 신의 수 구하기 (BFS, C 언어)

## 핵심 아이디어

### 1. 상태 수를 정확히 3,674,160으로 맞추기

2×2 큐브는 가운데 조각이 없어서 큐브 전체를 통째로 돌린 배치가 서로 같은 배치입니다. 이걸 그대로 두면 같은 배치가 24번씩 중복으로 세어집니다.

그래서 **조각 하나(DBL, 아래-뒤-왼쪽 모서리)를 고정**하고, 그 조각을 건드리지 않는 면인 **U(위), R(오른쪽), F(앞)** 만 돌립니다. 예를 들어 D(아래)를 돌리는 것은 "U를 반대로 돌리고 큐브 전체를 돌린 것"과 같으므로 U, R, F만으로 모든 배치를 만들 수 있습니다.

이렇게 하면 나머지 7개 조각에 대해

- 위치(순열): 7! = 5,040가지
- 방향: 각 조각이 3방향이지만 방향 합이 3의 배수여야 하므로 3^6 = 729가지

가 되어 전체 상태 수는 5,040 × 729 = **3,674,160**입니다.

### 2. 상태를 정수 하나로 바꾸기 (완전 해시)

- 순열은 Lehmer 코드(순열 순위)로 0 ~ 5,039 사이의 수로 바꿉니다.
- 방향은 앞 6개 조각의 방향을 3진수로 읽어 0 ~ 728 사이의 수로 바꿉니다. 7번째 조각 방향은 합 조건으로 자동으로 정해집니다.
- 상태 번호 = 순열 번호 × 729 + 방향 번호 → 0 ~ 3,674,159

번호가 빈틈없이 딱 맞기 때문에 해시 테이블 없이 배열 인덱스로 바로 쓸 수 있습니다.

### 3. 메모리 4MB 이하로 맞추기

상태마다 거리를 **4비트(니블)** 로 저장합니다. 최대 거리가 14 이하이므로 0 ~ 14는 거리, 15는 "아직 방문 안 함"으로 씁니다. 방문 기록과 거리를 한 배열로 합친 셈입니다.

- 3,674,160 / 2 = **1,837,080 바이트 (약 1.75MB)**

4MB 제한 안에 넉넉히 들어갑니다. 탐색 대기열(큐)은 `uint32_t` 배열로 따로 잡는데, 문제 조건에서 세지 않는다고 했으므로 제외합니다(약 14.7MB).

### 4. 두 가지 회전 세는 방식

- **QTM(90도 돌리기만 1번)**: U, U', R, R', F, F' → 6가지 이동
- **HTM(180도도 1번)**: 위 6개 + U2, R2, F2 → 9가지 이동

같은 면을 1번, 2번, 3번 연속 돌린 결과가 각각 90도, 180도, -90도(=270도)이므로, QTM일 때는 2번 돌린 결과만 건너뛰면 됩니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define N_PERM   5040          /* 7! */
#define N_ORI    729           /* 3^6 */
#define N_STATES (N_PERM * N_ORI)   /* 3,674,160 */
#define UNVISITED 15

/*
 * 모서리 조각 번호 (DBL은 고정이라 빠짐)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DRB
 *
 * 이동 정의: 이동 후 i번 자리에는 MCP[f][i]번 자리에 있던 조각이 오고,
 * 방향은 MCO[f][i]만큼 더해진다.
 */
static const int MCP[3][7] = {
    {3, 0, 1, 2, 4, 5, 6},   /* U */
    {4, 1, 2, 0, 6, 5, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6},   /* F */
};
static const int MCO[3][7] = {
    {0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0},   /* F */
};

/* ---------- 4비트 거리 배열 ---------- */
static inline int get_d(const uint8_t *d, uint32_t i)
{
    return (d[i >> 1] >> ((i & 1) * 4)) & 0xF;
}

static inline void set_d(uint8_t *d, uint32_t i, int v)
{
    int sh = (i & 1) * 4;
    d[i >> 1] = (uint8_t)((d[i >> 1] & ~(0xF << sh)) | (v << sh));
}

/* ---------- 상태 <-> 번호 ---------- */
static uint32_t encode(const int *cp, const int *co)
{
    uint32_t perm = 0, ori = 0;
    int i, j;

    /* Lehmer 코드: 0 ~ 5039 */
    for (i = 0; i < 7; i++) {
        int c = 0;
        for (j = i + 1; j < 7; j++)
            if (cp[j] < cp[i]) c++;
        perm = perm * (7 - i) + c;
    }

    /* 앞 6개 방향을 3진수로: 0 ~ 728 */
    for (i = 0; i < 6; i++)
        ori = ori * 3 + co[i];

    return perm * N_ORI + ori;
}

static void decode(uint32_t idx, int *cp, int *co)
{
    uint32_t perm = idx / N_ORI;
    uint32_t ori  = idx % N_ORI;
    int c[7], used[7] = {0};
    int i, j, sum = 0;

    for (i = 6; i >= 0; i--) {
        c[i] = perm % (7 - i);
        perm /= (7 - i);
    }
    for (i = 0; i < 7; i++) {
        int k = c[i];
        for (j = 0; j < 7; j++) {
            if (used[j]) continue;
            if (k == 0) { cp[i] = j; used[j] = 1; break; }
            k--;
        }
    }

    for (i = 5; i >= 0; i--) {
        co[i] = ori % 3;
        ori /= 3;
        sum += co[i];
    }
    co[6] = (3 - sum % 3) % 3;
}

/* 면 f를 시계 방향으로 90도 돌린다 */
static void apply_move(int *cp, int *co, int f)
{
    int ncp[7], nco[7], i;
    for (i = 0; i < 7; i++) {
        ncp[i] = cp[MCP[f][i]];
        nco[i] = (co[MCP[f][i]] + MCO[f][i]) % 3;
    }
    memcpy(cp, ncp, sizeof ncp);
    memcpy(co, nco, sizeof nco);
}

/* ---------- BFS ---------- */
static void bfs(int allow_half, uint8_t *dist, uint32_t *queue)
{
    long long cnt[16] = {0};
    uint32_t head = 0, tail = 0;
    int max_d = 0, d;

    memset(dist, 0xFF, (N_STATES + 1) / 2);   /* 전부 15 = 미방문 */

    set_d(dist, 0, 0);          /* 맞춰진 상태 = 0번 */
    queue[tail++] = 0;
    cnt[0] = 1;

    while (head < tail) {
        uint32_t s = queue[head++];
        int cur = get_d(dist, s);
        int cp[7], co[7], f, k;

        decode(s, cp, co);

        for (f = 0; f < 3; f++) {
            int tcp[7], tco[7];
            memcpy(tcp, cp, sizeof tcp);
            memcpy(tco, co, sizeof tco);

            for (k = 1; k <= 3; k++) {          /* 90, 180, 270도 */
                apply_move(tcp, tco, f);
                if (k == 2 && !allow_half) continue;   /* QTM은 180도 제외 */

                uint32_t t = encode(tcp, tco);
                if (get_d(dist, t) == UNVISITED) {
                    set_d(dist, t, cur + 1);
                    queue[tail++] = t;
                    cnt[cur + 1]++;
                    if (cur + 1 > max_d) max_d = cur + 1;
                }
            }
        }
    }

    printf("=== %s ===\n", allow_half ? "HTM (180도도 1번)" : "QTM (90도만 1번)");
    for (d = 0; d <= max_d; d++)
        printf("거리 %2d : %9lld\n", d, cnt[d]);
    printf("전체 상태 수 : %u (%s)\n", tail,
           tail == N_STATES ? "3,674,160과 일치" : "불일치!");
    printf("신의 수     : %d\n\n", max_d);
}

int main(void)
{
    uint8_t  *dist  = malloc((N_STATES + 1) / 2);         /* 약 1.75MB */
    uint32_t *queue = malloc(sizeof(uint32_t) * N_STATES); /* 대기열(제한 제외) */

    if (!dist || !queue) {
        fprintf(stderr, "메모리 할당 실패\n");
        return 1;
    }

    printf("방문+거리 배열 크기: %d 바이트\n\n", (N_STATES + 1) / 2);

    bfs(0, dist, queue);   /* QTM */
    bfs(1, dist, queue);   /* HTM */

    free(dist);
    free(queue);
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -o cube2 cube2.c
./cube2
```

## 예상 결과

2×2 큐브에 대해 알려진 값은 다음과 같습니다. 코드가 맞다면 같은 분포가 나와야 합니다.

| 거리 | QTM | HTM |
|---:|---:|---:|
| 0 | 1 | 1 |
| 1 | 6 | 9 |
| 2 | 27 | 54 |
| 3 | 120 | 321 |
| 4 | 534 | 1,847 |
| 5 | 2,256 | 9,992 |
| 6 | 8,969 | 50,136 |
| 7 | 33,058 | 227,536 |
| 8 | 114,149 | 870,072 |
| 9 | 360,508 | 1,887,748 |
| 10 | 930,588 | 623,800 |
| 11 | 1,350,852 | 2,644 |
| 12 | 782,536 | |
| 13 | 90,280 | |
| 14 | 276 | |
| 합계 | 3,674,160 | 3,674,160 |

- **QTM(90도만 1번으로 셀 때) 신의 수: 14**
- **HTM(180도도 1번으로 셀 때) 신의 수: 11**

## 정리

- DBL 조각을 고정하고 U, R, F만 돌려서 큐브 전체 회전 중복을 없앴고, 그래서 상태 수가 정확히 3,674,160이 됩니다.
- 순열은 Lehmer 코드, 방향은 3진수로 바꿔 상태를 0 ~ 3,674,159 사이 정수 하나로 표현했습니다.
- 거리를 4비트씩 저장하고 15를 미방문 표시로 써서, 방문 기록과 거리를 합쳐 약 1.75MB로 4MB 제한을 지킵니다.
- 같은 면을 연속으로 1, 2, 3번 돌리는 방식으로 90도, 180도, 270도 이동을 만들고, QTM일 때는 180도만 빼서 두 경우를 하나의 BFS 함수로 처리했습니다.
