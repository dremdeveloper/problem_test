2×2 큐브 전체 상태 공간을 BFS로 훑어서 신의 수를 구하는 C 코드를 드리겠습니다. 먼저 설계 아이디어를 짚고 코드를 보여 드릴게요.

## 1. 상태 수가 왜 3,674,160인가

2×2 큐브는 코너 조각 8개로만 이루어져 있습니다. 그런데 2×2에는 고정된 센터가 없어서, 큐브를 통째로 돌린 배치(24가지 방향)는 같은 배치로 봐야 합니다. 이걸 처리하는 가장 쉬운 방법은 **코너 하나를 고정하는 것**입니다.

- DBL(아래-뒤-왼쪽) 코너를 제자리, 방향 0으로 고정합니다.
- 그러면 이 코너를 건드리지 않는 면, 즉 **U, R, F 세 면만 돌리면** 됩니다. (D, L, B 면 돌리기는 반대편 면 돌리기 + 큐브 전체 회전과 같으므로 빠져도 됩니다.)
- 나머지 7개 코너의 위치: 7! = 5,040가지
- 나머지 7개 코너의 방향: 각 3가지인데, 방향 합이 3의 배수여야 하므로 마지막 하나는 결정됨 → 3^6 = 729가지
- 합계: 5,040 × 729 = **3,674,160**

그래서 상태를 `순열 번호(0~5039) × 729 + 방향 번호(0~728)` 하나의 정수로 인코딩하면, 0부터 3,674,159까지 빈틈없이 1:1 대응이 됩니다.

## 2. 메모리 4MB 맞추기

- 거리 배열 `uint8_t dist[3,674,160]` 하나로 **방문 여부와 거리를 동시에** 저장합니다. 아직 안 간 상태는 `0xFF`로 둡니다.
- 크기: 3,674,160바이트 ≈ 3.50MiB → 4MB(4,000,000바이트 기준이든 4MiB 기준이든) 이하입니다.
- 별도의 visited 비트맵이 필요 없으니 이게 가장 단순합니다.
- 회전 테이블(순열 5040×9, 방향 729×9, `uint16_t`)은 약 100KB라서, 혹시 이것까지 합쳐 세더라도 약 3.78MB로 4MB 안에 들어옵니다.
- 대기열은 조건에서 제외라고 하셨으니 `uint32_t` 배열(약 14.7MB)을 그냥 씁니다. 각 상태는 한 번씩만 들어가므로 크기 N이면 충분합니다.

## 3. 두 가지 측정 방식

- **QTM(90도만 한 번)**: U, U', R, R', F, F' → 6가지 동작
- **HTM(180도도 한 번)**: 위 6개 + U2, R2, F2 → 9가지 동작

같은 테이블을 만들어 두고, BFS를 돌릴 때 사용할 동작 목록만 바꿔서 두 번 실행합니다.

## 4. 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define N_PERM    5040u                 /* 7!  */
#define N_ORI     729u                  /* 3^6 */
#define N_STATE   (N_PERM * N_ORI)      /* 3,674,160 */
#define N_MOVE    9                     /* U U2 U' R R2 R' F F2 F' */
#define UNVISITED 0xFF

/*
 * 코너 번호 (Kociemba 표기)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DBL 7:DRB
 * 6번(DBL)을 고정하고 U, R, F 면만 돌린다.
 *
 * cp[i] : i번 자리에 들어와 있는 코너 번호
 * co[i] : i번 자리 코너의 방향(0,1,2)
 */
typedef struct {
    uint8_t cp[8];
    uint8_t co[8];
} Cube;

/* 시계 방향 90도 회전 하나씩 */
static const Cube BASE_MOVE[3] = {
    /* U */ {{3, 0, 1, 2, 4, 5, 6, 7}, {0, 0, 0, 0, 0, 0, 0, 0}},
    /* R */ {{4, 1, 2, 0, 7, 5, 6, 3}, {2, 0, 0, 1, 1, 0, 0, 2}},
    /* F */ {{1, 5, 2, 3, 0, 4, 6, 7}, {1, 2, 0, 0, 2, 1, 0, 0}},
};

static const char *MOVE_NAME[N_MOVE] = {
    "U", "U2", "U'", "R", "R2", "R'", "F", "F2", "F'"
};

/* 고정 코너(6번 자리)를 뺀 7개 자리 */
static const int POS[7] = {0, 1, 2, 3, 4, 5, 7};

/* 회전 테이블: 순열과 방향은 서로 독립적으로 변한다 */
static uint16_t perm_move[N_PERM][N_MOVE];
static uint16_t ori_move[N_ORI][N_MOVE];

/* 방문 기록 + 거리 (이것 하나뿐) */
static uint8_t dist[N_STATE];

/* a 상태에 b 동작을 적용한 결과 */
static void multiply(const Cube *a, const Cube *b, Cube *out)
{
    for (int i = 0; i < 8; i++) {
        out->cp[i] = a->cp[b->cp[i]];
        out->co[i] = (uint8_t)((a->co[b->cp[i]] + b->co[i]) % 3);
    }
}

/* ---------- 순열 <-> 번호 (Lehmer code) ---------- */
static int encode_perm(const uint8_t cp[8])
{
    int p[7];
    for (int i = 0; i < 7; i++) {
        int v = cp[POS[i]];
        p[i] = (v == 7) ? 6 : v;        /* 코너 번호를 0~6으로 압축 */
    }
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int smaller = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) smaller++;
        r = r * (7 - i) + smaller;
    }
    return r;                            /* 0 ~ 5039 */
}

static void decode_perm(int r, uint8_t cp[8])
{
    int s[7];
    for (int i = 6; i >= 0; i--) {
        s[i] = r % (7 - i);
        r /= (7 - i);
    }
    int used[7] = {0};
    for (int i = 0; i < 7; i++) {
        int k = s[i], v;
        for (v = 0; v < 7; v++) {
            if (!used[v]) {
                if (k == 0) break;
                k--;
            }
        }
        used[v] = 1;
        cp[POS[i]] = (uint8_t)(v == 6 ? 7 : v);
    }
    cp[6] = 6;                           /* 고정 코너 */
}

/* ---------- 방향 <-> 번호 (3진수) ---------- */
static int encode_ori(const uint8_t co[8])
{
    int r = 0;
    for (int i = 0; i < 6; i++)          /* 자리 0~5만 저장 */
        r = r * 3 + co[POS[i]];
    return r;                            /* 0 ~ 728 */
}

static void decode_ori(int r, uint8_t co[8])
{
    int sum = 0;
    for (int i = 5; i >= 0; i--) {
        co[POS[i]] = (uint8_t)(r % 3);
        sum += r % 3;
        r /= 3;
    }
    co[6] = 0;                           /* 고정 코너 */
    co[7] = (uint8_t)((3 - sum % 3) % 3);/* 방향 합이 3의 배수가 되도록 */
}

/* ---------- 회전 테이블 만들기 ---------- */
static void build_tables(void)
{
    Cube mv[N_MOVE];
    for (int f = 0; f < 3; f++) {
        mv[f * 3] = BASE_MOVE[f];                                  /* X  */
        for (int k = 1; k < 3; k++)
            multiply(&mv[f * 3 + k - 1], &BASE_MOVE[f], &mv[f * 3 + k]); /* X2, X' */
    }

    Cube c, out;

    memset(&c, 0, sizeof c);             /* 방향은 전부 0 */
    for (int p = 0; p < (int)N_PERM; p++) {
        decode_perm(p, c.cp);
        for (int m = 0; m < N_MOVE; m++) {
            multiply(&c, &mv[m], &out);
            perm_move[p][m] = (uint16_t)encode_perm(out.cp);
        }
    }

    for (int i = 0; i < 8; i++) c.cp[i] = (uint8_t)i;  /* 순열은 항등 */
    for (int o = 0; o < (int)N_ORI; o++) {
        decode_ori(o, c.co);
        for (int m = 0; m < N_MOVE; m++) {
            multiply(&c, &mv[m], &out);
            ori_move[o][m] = (uint16_t)encode_ori(out.co);
        }
    }
}

/* ---------- 너비 우선 탐색 ---------- */
static int bfs(const int *moves, int n_moves, const char *title, uint32_t *queue)
{
    long long cnt[32] = {0};
    uint32_t head = 0, tail = 0;

    memset(dist, UNVISITED, sizeof dist);

    uint32_t solved = 0;                 /* 맞춘 상태: 순열 0, 방향 0 */
    dist[solved] = 0;
    queue[tail++] = solved;

    while (head < tail) {
        uint32_t s = queue[head++];
        uint8_t d = dist[s];
        cnt[d]++;

        uint32_t p = s / N_ORI;
        uint32_t o = s % N_ORI;

        for (int k = 0; k < n_moves; k++) {
            int m = moves[k];
            uint32_t t = (uint32_t)perm_move[p][m] * N_ORI + ori_move[o][m];
            if (dist[t] == UNVISITED) {
                dist[t] = (uint8_t)(d + 1);
                queue[tail++] = t;
            }
        }
    }

    printf("=== %s ===\n", title);
    printf("사용 동작:");
    for (int k = 0; k < n_moves; k++) printf(" %s", MOVE_NAME[moves[k]]);
    printf("\n");

    long long total = 0;
    int god = 0;
    for (int d = 0; d < 32; d++) {
        if (cnt[d] == 0) continue;
        printf("거리 %2d : %9lld\n", d, cnt[d]);
        total += cnt[d];
        god = d;
    }
    printf("전체 상태 수 : %lld (%s)\n", total,
           total == (long long)N_STATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수      : %d\n\n", god);
    return god;
}

int main(void)
{
    uint32_t *queue = (uint32_t *)malloc(sizeof(uint32_t) * N_STATE);
    if (!queue) {
        fprintf(stderr, "대기열 메모리 할당 실패\n");
        return 1;
    }

    build_tables();

    printf("방문/거리 배열 크기 : %zu 바이트 (%.2f MiB)\n",
           sizeof dist, sizeof dist / 1048576.0);
    printf("회전 테이블 크기    : %zu 바이트\n\n",
           sizeof perm_move + sizeof ori_move);

    /* 90도만 한 번으로 세기 (QTM) */
    const int qtm[] = {0, 2, 3, 5, 6, 8};               /* U U' R R' F F' */
    /* 180도도 한 번으로 세기 (HTM) */
    const int htm[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};      /* 9가지 전부 */

    int q = bfs(qtm, 6, "QTM: 90도 회전만 1수", queue);
    int h = bfs(htm, 9, "HTM: 180도 회전도 1수", queue);

    printf("결론: QTM 신의 수 = %d, HTM 신의 수 = %d\n", q, h);

    free(queue);
    return 0;
}
```

컴파일과 실행은 이렇게 하시면 됩니다.

```
gcc -O2 -o cube2 cube2.c
./cube2
```

## 5. 기대 결과

2×2 큐브의 거리 분포는 잘 알려진 값이 있어서, 코드가 맞다면 아래와 같이 나와야 합니다.

**HTM (180도도 1수)**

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
| 합계 | 3,674,160 |

→ **신의 수 11**

**QTM (90도만 1수)**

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
| 합계 | 3,674,160 |

→ **신의 수 14**

## 6. 몇 가지 덧붙이면

- **왜 순열/방향을 따로 테이블로 만드나요?** 코너 방향 변화식 `co'[i] = co[b.cp[i]] + b.co[i]`에는 현재 순열이 들어가지 않습니다. 그래서 순열 5,040개와 방향 729개에 대해 따로따로 테이블을 만들어도 되고, 3백만 개 상태 전체에 대한 테이블보다 훨씬 작습니다. BFS 중에는 매번 큐브를 복원할 필요 없이 테이블 두 번 조회로 다음 상태가 나옵니다.
- **메모리를 더 줄이고 싶다면** 거리를 4비트(니블)씩 묶어 저장하면 약 1.75MiB로 줄일 수 있습니다. 최대 거리가 14라 0~14 + 미방문 표시 15로 딱 맞습니다. 다만 지금 조건(4MB)에서는 1바이트 배열로도 충분해서 코드를 단순하게 두었습니다.
- **상태 수 검증**: BFS가 도달한 상태 수가 정확히 3,674,160이면, 인코딩이 빈틈없고 U/R/F 세 면 회전만으로 모든 배치에 도달한다는 뜻입니다. 코드 끝에서 이 값을 자동으로 비교해 출력합니다.
