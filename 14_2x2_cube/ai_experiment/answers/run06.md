# 2×2 루빅스 큐브 신의 수 구하기 (C, BFS)

## 접근 방법

### 1. 상태 수를 3,674,160으로 맞추는 방법
2×2 큐브는 가운데 조각이 없어서 큐브 전체를 돌린 배치를 모두 같은 배치로 봐야 합니다. 그러려면 **모서리 조각 하나(DBL, 아래-뒤-왼쪽)를 고정**하고, 그 조각에 닿지 않는 세 면 **U, R, F만 돌리면** 됩니다. L, D, B를 돌리는 건 U, R, F를 돌리고 큐브 전체를 회전한 것과 같기 때문에 이렇게 해도 잃는 배치가 없습니다.

그러면 남은 모서리 조각은 7개이고,

- 7개 조각의 위치 배열: 7! = 5,040가지
- 7개 조각의 방향: 각각 3가지지만 방향 합이 3의 배수여야 하므로 3^6 = 729가지

전체 상태 수는 5,040 × 729 = **3,674,160**입니다.

### 2. 상태를 정수 하나로 바꾸기
- 위치 배열은 **레머 코드(Lehmer code)** 로 0 ~ 5039 사이 정수로 바꿉니다.
- 방향은 앞 6개 조각의 방향을 3진수로 읽어 0 ~ 728 사이 정수로 바꿉니다. 7번째 조각 방향은 합 조건으로 자동으로 정해집니다.
- 상태 번호 = 위치 번호 × 729 + 방향 번호 (0 ~ 3,674,159)

### 3. 이동 표를 미리 만들어 두기
모서리 조각 모델(Kociemba 방식)에서 어떤 상태 s에 동작 m을 적용하면

- 새 위치: `cp'[i] = s.cp[m.cp[i]]`
- 새 방향: `co'[i] = (s.co[m.cp[i]] + m.co[i]) % 3`

이 됩니다. 새 위치는 옛 위치에만, 새 방향은 옛 방향에만 의존하므로, 위치 이동 표(5040 × 9)와 방향 이동 표(729 × 9)를 따로 만들어 두면 BFS 중에는 표 두 번 조회로 다음 상태를 구할 수 있습니다.

동작 9가지 번호: `U, U2, U', R, R2, R', F, F2, F'`
- 180도도 한 번으로 세는 경우(HTM): 9가지 모두 사용
- 90도만 한 번으로 세는 경우(QTM): `U, U', R, R', F, F'` 6가지만 사용 (180도는 90도 두 번으로 자연스럽게 세어짐)

### 4. 메모리
방문 여부와 거리를 **바이트 배열 하나**로 함께 저장합니다. 값이 `0xFF`면 아직 방문 안 함, 그 외에는 거리입니다.

- `dist[3,674,160]` (1바이트씩) = 3,674,160바이트 ≈ 3.50MiB → 4MB(4,194,304바이트) 이하
- 이동 표(약 100KB)를 더해도 약 3.78MB로 4MB 안에 들어갑니다.
- 탐색 대기열(`uint32_t` × 3,674,160 ≈ 14MB)은 조건에 따라 계산에서 뺍니다.

더 여유를 두고 싶다면 거리를 4비트(니블)로 저장해 약 1.84MB로 줄일 수도 있습니다. 거리 최댓값이 14라서 4비트로 충분하고, 15를 "미방문"으로 쓰면 됩니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NC        7                    /* DBL을 뺀 모서리 조각 수 */
#define NPERM     5040                 /* 7! */
#define NORI      729                  /* 3^6 */
#define NSTATE    (NPERM * NORI)       /* 3,674,160 */
#define NMOVE     9                    /* U U2 U' R R2 R' F F2 F' */
#define UNVISITED 0xFF

typedef struct {
    int cp[NC];   /* 위치 i에 있는 조각 번호 */
    int co[NC];   /* 위치 i에 있는 조각의 방향 (0,1,2) */
} Cube;

/*
 * 모서리 번호 (Kociemba 기준, DBL 제외 후 다시 번호 매김)
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DRB   (DBL은 고정)
 */
static const Cube BASE[3] = {
    /* U */ { {3, 0, 1, 2, 4, 5, 6}, {0, 0, 0, 0, 0, 0, 0} },
    /* R */ { {4, 1, 2, 0, 6, 5, 3}, {2, 0, 0, 1, 1, 0, 2} },
    /* F */ { {1, 5, 2, 3, 0, 4, 6}, {1, 2, 0, 0, 2, 1, 0} },
};

static const char *MOVE_NAME[NMOVE] = {
    "U", "U2", "U'", "R", "R2", "R'", "F", "F2", "F'"
};

static uint16_t permMove[NPERM][NMOVE];
static uint16_t oriMove[NORI][NMOVE];

/* 방문 기록 + 거리 (1바이트씩, 0xFF = 미방문) : 3,674,160 바이트 */
static uint8_t dist[NSTATE];

/* out = a * b  (상태 a에 동작 b를 적용) */
static void multiply(const Cube *a, const Cube *b, Cube *out)
{
    for (int i = 0; i < NC; i++) {
        out->cp[i] = a->cp[b->cp[i]];
        out->co[i] = (a->co[b->cp[i]] + b->co[i]) % 3;
    }
}

/* ---------- 위치 배열 <-> 정수 (레머 코드) ---------- */
static int encodePerm(const int p[NC])
{
    int idx = 0;
    for (int i = 0; i < NC; i++) {
        int cnt = 0;
        for (int j = i + 1; j < NC; j++)
            if (p[j] < p[i]) cnt++;
        idx = idx * (NC - i) + cnt;
    }
    return idx;
}

static void decodePerm(int idx, int p[NC])
{
    int digit[NC];
    for (int i = NC - 1; i >= 0; i--) {
        int base = NC - i;
        digit[i] = idx % base;
        idx /= base;
    }
    int used[NC] = {0};
    for (int i = 0; i < NC; i++) {
        int k = digit[i];
        for (int v = 0; v < NC; v++) {
            if (used[v]) continue;
            if (k == 0) { p[i] = v; used[v] = 1; break; }
            k--;
        }
    }
}

/* ---------- 방향 <-> 정수 (앞 6개를 3진수로) ---------- */
static int encodeOri(const int co[NC])
{
    int idx = 0;
    for (int i = 0; i < NC - 1; i++)
        idx = idx * 3 + co[i];
    return idx;
}

static void decodeOri(int idx, int co[NC])
{
    int sum = 0;
    for (int i = NC - 2; i >= 0; i--) {
        co[i] = idx % 3;
        idx /= 3;
        sum += co[i];
    }
    co[NC - 1] = (3 - sum % 3) % 3;   /* 방향 합이 3의 배수가 되도록 */
}

/* ---------- 이동 표 만들기 ---------- */
static void buildTables(void)
{
    Cube moves[NMOVE];
    for (int f = 0; f < 3; f++) {
        moves[3 * f + 0] = BASE[f];                               /* 90도  */
        multiply(&moves[3 * f + 0], &BASE[f], &moves[3 * f + 1]); /* 180도 */
        multiply(&moves[3 * f + 1], &BASE[f], &moves[3 * f + 2]); /* 270도 */
    }

    /* 간단한 자체 점검: 기본 동작을 4번 하면 제자리여야 함 */
    for (int f = 0; f < 3; f++) {
        Cube c;
        multiply(&moves[3 * f + 2], &BASE[f], &c);
        for (int i = 0; i < NC; i++) {
            if (c.cp[i] != i || c.co[i] != 0) {
                fprintf(stderr, "move table error: %s^4 != identity\n",
                        MOVE_NAME[3 * f]);
                exit(1);
            }
        }
    }

    Cube s, t;
    for (int p = 0; p < NPERM; p++) {
        decodePerm(p, s.cp);
        for (int i = 0; i < NC; i++) s.co[i] = 0;
        for (int m = 0; m < NMOVE; m++) {
            multiply(&s, &moves[m], &t);
            permMove[p][m] = (uint16_t)encodePerm(t.cp);
        }
    }
    for (int o = 0; o < NORI; o++) {
        decodeOri(o, s.co);
        for (int i = 0; i < NC; i++) s.cp[i] = i;
        for (int m = 0; m < NMOVE; m++) {
            multiply(&s, &moves[m], &t);
            oriMove[o][m] = (uint16_t)encodeOri(t.co);
        }
    }
}

/* ---------- 너비 우선 탐색 ---------- */
static void bfs(const char *title, const int *ms, int nm, uint32_t *queue)
{
    long long count[32] = {0};
    size_t head = 0, tail = 0;
    int maxd = 0;

    memset(dist, UNVISITED, sizeof(dist));

    dist[0] = 0;              /* 맞춰진 상태: 위치 0, 방향 0 → 번호 0 */
    queue[tail++] = 0;

    while (head < tail) {
        uint32_t cur = queue[head++];
        int d = dist[cur];
        count[d]++;
        if (d > maxd) maxd = d;

        int p = (int)(cur / NORI);
        int o = (int)(cur % NORI);
        for (int k = 0; k < nm; k++) {
            int m = ms[k];
            uint32_t nx = (uint32_t)permMove[p][m] * NORI + oriMove[o][m];
            if (dist[nx] == UNVISITED) {
                dist[nx] = (uint8_t)(d + 1);
                queue[tail++] = nx;
            }
        }
    }

    printf("=== %s ===\n", title);
    long long total = 0;
    for (int d = 0; d <= maxd; d++) {
        printf("거리 %2d : %9lld\n", d, count[d]);
        total += count[d];
    }
    printf("전체 상태 수 : %lld (%s)\n", total,
           total == NSTATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수      : %d\n\n", maxd);
}

int main(void)
{
    uint32_t *queue = malloc(sizeof(uint32_t) * NSTATE);  /* 대기열: 메모리 계산 제외 */
    if (!queue) { fprintf(stderr, "malloc failed\n"); return 1; }

    buildTables();

    printf("방문/거리 배열 크기: %zu bytes (4MB = 4,194,304 bytes)\n\n",
           sizeof(dist));

    /* 180도도 한 번으로 셈 (Half-Turn Metric) */
    const int htm[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    bfs("180도 회전도 1수 (HTM)", htm, 9, queue);

    /* 90도만 한 번으로 셈 (Quarter-Turn Metric) */
    const int qtm[] = {0, 2, 3, 5, 6, 8};   /* U U' R R' F F' */
    bfs("90도 회전만 1수 (QTM)", qtm, 6, queue);

    free(queue);
    return 0;
}
```

컴파일과 실행:

```
gcc -O2 -o cube2 cube2.c
./cube2
```

## 예상 결과

2×2 큐브에 대해 알려진 값은 다음과 같습니다. 프로그램이 제대로 동작하면 같은 숫자가 나와야 합니다.

**180도도 1수로 세는 경우 (HTM) → 신의 수 11**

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

**90도만 1수로 세는 경우 (QTM) → 신의 수 14**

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

## 정리
- DBL 조각을 고정하고 U, R, F만 돌리면 큐브 전체 회전으로 겹치는 배치가 사라져 상태 수가 정확히 3,674,160이 됩니다.
- 상태를 `위치 번호 × 729 + 방향 번호`로 바꿔 1바이트 배열 하나에 방문 여부와 거리를 함께 저장하므로 3,674,160바이트(약 3.5MiB)로 4MB 조건을 만족합니다.
- 결과적으로 신의 수는 180도를 1수로 세면 **11**, 90도만 1수로 세면 **14**입니다.
