2×2 큐브는 가운데 조각이 없어서 큐브를 통째로 돌린 배치(24가지 방향)를 같은 상태로 봐야 합니다. 이걸 처리하는 가장 깔끔한 방법은 **모서리 조각 하나(DBL, 아래-뒤-왼쪽)를 고정**하고, 그 조각을 건드리지 않는 U, R, F 세 면만 돌리는 것입니다. L, D, B를 돌리는 것은 큐브 전체 회전 + U/R/F 돌리기와 같으므로 이렇게 해도 잃는 배치가 없습니다.

그러면 상태 수는 이렇게 됩니다.

- 나머지 7개 조각의 위치(순열): 7! = 5,040
- 7개 조각의 방향: 각 3가지지만 방향 합이 3의 배수여야 하므로 마지막 하나는 자동 결정 → 3^6 = 729
- 합계: 5,040 × 729 = **3,674,160**

2×2는 모서리만 있어서 짝홀(parity) 제약이 없으므로 이 3,674,160개가 전부 실제로 도달 가능합니다. 즉 BFS가 끝났을 때 방문한 상태 수가 정확히 3,674,160이 되어야 합니다.

## 메모리 설계

- 상태 번호 = (순열 순위) × 729 + (방향 번호), 범위 0 ~ 3,674,159
- 거리 배열 `dist[3674160]`을 `uint8_t`로 잡고, `0xFF`를 "아직 방문 안 함"으로 씁니다. 방문 기록과 거리를 한 배열로 합친 것입니다. → 3,674,160바이트
- 돌리기 표: 순열 표 5,040×3×2바이트 = 30,240바이트, 방향 표 729×3×2바이트 = 4,374바이트
- 합계 약 3,708,774바이트로, 4MB(4,194,304바이트)는 물론 4,000,000바이트 기준으로도 안에 들어옵니다.
- 대기열(`uint32_t` × 3,674,160 ≈ 14.7MB)은 조건대로 계산에서 뺐습니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NPERM   5040            /* 7! */
#define NORI    729             /* 3^6 */
#define NSTATE  (NPERM * NORI)  /* 3,674,160 */
#define UNVISITED 0xFF

/*
 * 모서리 위치 번호
 * 0:URF 1:UFL 2:ULB 3:UBR 4:DFR 5:DLF 6:DRB 7:DBL(고정)
 *
 * moveCp[m][i] : 돌린 뒤 위치 i에 오는 조각이 원래 있던 위치
 * moveCo[m][i] : 그때 더해지는 방향 변화
 * m = 0:U, 1:R, 2:F (모두 시계 방향 90도)
 */
static const int moveCp[3][8] = {
    {3, 0, 1, 2, 4, 5, 6, 7},   /* U */
    {4, 1, 2, 0, 6, 5, 3, 7},   /* R */
    {1, 5, 2, 3, 0, 4, 6, 7},   /* F */
};
static const int moveCo[3][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 2, 0},   /* R */
    {1, 2, 0, 0, 2, 1, 0, 0},   /* F */
};

static uint16_t permMove[NPERM][3];
static uint16_t oriMove[NORI][3];
static uint8_t  dist[NSTATE];   /* 방문 기록 + 거리 */

static const int fact[8] = {1, 1, 2, 6, 24, 120, 720, 5040};

/* 7개 원소 순열 <-> 0..5039 */
static int perm_rank(const int p[7])
{
    int r = 0;
    for (int i = 0; i < 7; i++) {
        int c = 0;
        for (int j = i + 1; j < 7; j++)
            if (p[j] < p[i]) c++;
        r += c * fact[6 - i];
    }
    return r;
}

static void perm_unrank(int r, int p[7])
{
    int used[7] = {0};
    for (int i = 0; i < 7; i++) {
        int c = r / fact[6 - i];
        r %= fact[6 - i];
        for (int j = 0; j < 7; j++) {
            if (used[j]) continue;
            if (c == 0) { p[i] = j; used[j] = 1; break; }
            c--;
        }
    }
}

/* 방향 7개(앞 6개만 자유) <-> 0..728 */
static int ori_rank(const int o[7])
{
    int r = 0;
    for (int i = 0; i < 6; i++) r = r * 3 + o[i];
    return r;
}

static void ori_unrank(int r, int o[7])
{
    int s = 0;
    for (int i = 5; i >= 0; i--) {
        o[i] = r % 3;
        r /= 3;
        s += o[i];
    }
    o[6] = (3 - s % 3) % 3;
}

static void build_tables(void)
{
    int p[7], q[7], o[7], n[7];

    for (int r = 0; r < NPERM; r++) {
        perm_unrank(r, p);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 7; i++) q[i] = p[moveCp[m][i]];
            permMove[r][m] = (uint16_t)perm_rank(q);
        }
    }

    for (int r = 0; r < NORI; r++) {
        ori_unrank(r, o);
        for (int m = 0; m < 3; m++) {
            for (int i = 0; i < 7; i++)
                n[i] = (o[moveCp[m][i]] + moveCo[m][i]) % 3;
            oriMove[r][m] = (uint16_t)ori_rank(n);
        }
    }
}

/* allowHalf = 0: 90도만 한 번(QTM), 1: 180도도 한 번(HTM) */
static void bfs(int allowHalf, uint32_t *queue)
{
    long count[32] = {0};
    uint32_t head = 0, tail = 0;
    int maxd = 0;

    memset(dist, UNVISITED, sizeof dist);
    dist[0] = 0;                 /* 맞춰진 상태: 순열 0, 방향 0 */
    queue[tail++] = 0;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = dist[s];
        int p = (int)(s / NORI);
        int o = (int)(s % NORI);

        for (int m = 0; m < 3; m++) {
            int pp = p, oo = o;
            for (int k = 1; k <= 3; k++) {      /* 90, 180, 270도 */
                pp = permMove[pp][m];
                oo = oriMove[oo][m];
                if (k == 2 && !allowHalf) continue;   /* QTM에서 180도는 한 번이 아님 */
                uint32_t t = (uint32_t)pp * NORI + (uint32_t)oo;
                if (dist[t] == UNVISITED) {
                    dist[t] = (uint8_t)(d + 1);
                    queue[tail++] = t;
                }
            }
        }
    }

    for (uint32_t i = 0; i < NSTATE; i++) {
        if (dist[i] != UNVISITED) {
            count[dist[i]]++;
            if (dist[i] > maxd) maxd = dist[i];
        }
    }

    printf("== %s ==\n", allowHalf ? "HTM (180도도 1회)" : "QTM (90도만 1회)");
    for (int d = 0; d <= maxd; d++)
        printf("%2d : %8ld\n", d, count[d]);
    printf("방문한 상태 수 : %u (%s)\n", tail,
           tail == NSTATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수       : %d\n\n", maxd);
}

int main(void)
{
    uint32_t *queue = malloc(sizeof(uint32_t) * NSTATE);
    if (!queue) {
        fprintf(stderr, "대기열 메모리 할당 실패\n");
        return 1;
    }

    build_tables();

    printf("방문/거리 + 돌리기 표 메모리: %zu 바이트 (한도 4,194,304)\n\n",
           sizeof dist + sizeof permMove + sizeof oriMove);

    bfs(0, queue);   /* 90도만 */
    bfs(1, queue);   /* 180도 포함 */

    free(queue);
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -std=c99 -o cube2 cube2.c
./cube2
```

## 예상 결과

2×2 큐브의 신의 수는 잘 알려져 있어서, 제대로 돌면 아래 분포가 나와야 합니다.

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

두 경우 모두 합계가 3,674,160입니다.

## 참고

- 거리 최댓값이 14라서 4비트면 충분합니다. 메모리를 더 줄이고 싶다면 `dist`를 한 바이트에 두 상태씩(니블) 넣으면 약 1.84MB가 됩니다. 지금 구조로도 4MB 안에 들어오므로 코드가 단순한 바이트 방식을 택했습니다.
- 대기열까지 없애고 싶다면, 대기열 대신 "거리가 d인 상태를 `dist` 배열 전체에서 훑어 이웃을 d+1로 표시"하는 과정을 d = 0, 1, 2, …로 반복하는 방식도 있습니다. 조금 느리지만 추가 메모리가 거의 없습니다.
- 방문 수가 3,674,160보다 적게 나오면 돌리기 표(`moveCp`, `moveCo`)의 방향 값이 잘못 들어간 경우가 대부분입니다. 각 돌리기의 `moveCo` 합이 3의 배수인지 먼저 확인해 보세요.
