2×2 큐브는 상태 공간이 작아서(약 367만 개) 전수 BFS가 충분히 가능합니다. 핵심 아이디어 몇 가지를 먼저 정리하고 코드를 드리겠습니다.

## 설계 포인트

### 1. 코너 하나를 고정해서 상태 수를 3,674,160으로 맞추기

2×2 큐브는 가운데 조각이 없어서, 큐브 전체를 공중에서 돌린 것(24가지 방향)도 다른 배치처럼 보입니다. 이걸 그대로 세면 상태 수가 24배로 부풀어 88,179,840이 됩니다.

그래서 **DBL(아래-뒤-왼쪽) 코너를 고정**하고, 이 코너를 건드리지 않는 **U, R, F 세 면만 돌립니다.** L은 R을 반대로 돌리고 큐브를 통째로 돌린 것과 같으므로, U/R/F만으로 모든 배치를 표현할 수 있습니다. 이렇게 하면

- 남은 7개 코너의 위치: 7! = 5,040
- 방향: 7개 중 6개만 자유(마지막 하나는 방향 합이 3의 배수라는 조건으로 결정) → 3^6 = 729
- 전체: 5,040 × 729 = **3,674,160**

으로 정확히 맞아떨어집니다.

### 2. 상태 → 정수 인덱스

- 순열은 레머 코드(Lehmer code)로 0 ~ 5039 사이 순위로 바꿉니다.
- 방향은 앞 6개 코너의 방향을 3진수로 읽어 0 ~ 728로 바꿉니다.
- 인덱스 = 순열 순위 × 729 + 방향 번호

순열이 바뀌는 방식은 방향과 무관하고, 방향이 바뀌는 방식도 순열 번호와 무관하므로 **순열 이동표(5040×3)와 방향 이동표(729×3)를 따로** 만들어 두면 BFS 중에는 표만 찾아보면 됩니다.

### 3. 메모리: 상태당 4비트(니블)

거리 최댓값은 14(90도 기준) 이하이므로 4비트에 들어갑니다. 값 15(0xF)를 "아직 방문 안 함"으로 쓰면 방문 기록과 거리를 한 배열로 합칠 수 있습니다.

- 거리/방문 배열: 3,674,160 / 2 = **1,837,080바이트(약 1.75MB)**
- 이동표: 5040×3×2 + 729×3×2 ≈ 34KB
- 합계 약 1.87MB → 4MB 조건 만족

(대기열은 조건에서 빠지므로 `uint32_t` 배열 하나로 단순하게 잡았습니다. 약 14.7MB입니다.)

### 4. 두 가지 거리 기준

- **QTM(90도만 1회)**: 각 면을 시계 방향 90도, 반시계 90도 → 6가지 이웃
- **HTM(180도도 1회)**: 90도, 180도, 270도 → 9가지 이웃

같은 BFS 함수에 플래그만 넘겨서 두 번 돌립니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/*
 * 코너 번호 (DBL 코너는 고정해서 저장하지 않음)
 *   0: URF  1: UFL  2: ULB  3: UBR
 *   4: DFR  5: DLF  6: DRB  (7: DBL 고정)
 *
 * 이동 정의 (Kociemba 방식의 "replaced-by" 표현)
 *   새 cp[i] = cp[mvCp[m][i]]
 *   새 co[i] = (co[mvCp[m][i]] + mvCo[m][i]) % 3
 */

#define NCORNER 7
#define NPERM   5040              /* 7!  */
#define NORI    729               /* 3^6 */
#define NSTATE  (NPERM * NORI)    /* 3,674,160 */
#define NMOVE   3                 /* U, R, F */
#define UNVISITED 0xF

static const char *moveName[NMOVE] = { "U", "R", "F" };

static const int mvCp[NMOVE][NCORNER] = {
    {3, 0, 1, 2, 4, 5, 6},   /* U */
    {4, 1, 2, 0, 6, 5, 3},   /* R */
    {1, 5, 2, 3, 0, 4, 6},   /* F */
};

static const int mvCo[NMOVE][NCORNER] = {
    {0, 0, 0, 0, 0, 0, 0},   /* U */
    {2, 0, 0, 1, 1, 0, 2},   /* R */
    {1, 2, 0, 0, 2, 1, 0},   /* F */
};

static int fact[NCORNER + 1];
static uint16_t permMove[NPERM][NMOVE];
static uint16_t oriMove[NORI][NMOVE];

/* ---------- 순열 <-> 순위 (Lehmer code) ---------- */

static int perm_rank(const int *p)
{
    int r = 0;
    for (int i = 0; i < NCORNER; i++) {
        int c = 0;
        for (int j = i + 1; j < NCORNER; j++)
            if (p[j] < p[i]) c++;
        r += c * fact[NCORNER - 1 - i];
    }
    return r;
}

static void perm_unrank(int r, int *p)
{
    int used[NCORNER] = {0};
    for (int i = 0; i < NCORNER; i++) {
        int f = fact[NCORNER - 1 - i];
        int c = r / f;
        r %= f;
        for (int j = 0; j < NCORNER; j++) {
            if (used[j]) continue;
            if (c == 0) { p[i] = j; used[j] = 1; break; }
            c--;
        }
    }
}

/* ---------- 방향 <-> 번호 (앞 6개를 3진수로) ---------- */

static int ori_encode(const int *co)
{
    int o = 0;
    for (int i = NCORNER - 2; i >= 0; i--)
        o = o * 3 + co[i];
    return o;
}

static void ori_decode(int o, int *co)
{
    int sum = 0;
    for (int i = 0; i < NCORNER - 1; i++) {
        co[i] = o % 3;
        o /= 3;
        sum += co[i];
    }
    co[NCORNER - 1] = (3 - sum % 3) % 3;   /* 방향 합은 3의 배수 */
}

/* ---------- 이동표 만들기 ---------- */

static void build_tables(void)
{
    fact[0] = 1;
    for (int i = 1; i <= NCORNER; i++) fact[i] = fact[i - 1] * i;

    int cp[NCORNER], np[NCORNER];
    for (int p = 0; p < NPERM; p++) {
        perm_unrank(p, cp);
        for (int m = 0; m < NMOVE; m++) {
            for (int i = 0; i < NCORNER; i++)
                np[i] = cp[mvCp[m][i]];
            permMove[p][m] = (uint16_t)perm_rank(np);
        }
    }

    int co[NCORNER], no[NCORNER];
    for (int o = 0; o < NORI; o++) {
        ori_decode(o, co);
        for (int m = 0; m < NMOVE; m++) {
            for (int i = 0; i < NCORNER; i++)
                no[i] = (co[mvCp[m][i]] + mvCo[m][i]) % 3;
            oriMove[o][m] = (uint16_t)ori_encode(no);
        }
    }
}

/* ---------- 4비트 거리 배열 ---------- */

static inline int nib_get(const uint8_t *a, uint32_t i)
{
    return (a[i >> 1] >> ((i & 1) << 2)) & 0xF;
}

static inline void nib_set(uint8_t *a, uint32_t i, int v)
{
    int sh = (i & 1) << 2;
    a[i >> 1] = (uint8_t)((a[i >> 1] & ~(0xF << sh)) | ((v & 0xF) << sh));
}

/* ---------- BFS ---------- */

static void bfs(int htm)
{
    size_t distBytes = (NSTATE + 1) / 2;
    uint8_t  *dist  = malloc(distBytes);
    uint32_t *queue = malloc((size_t)NSTATE * sizeof(uint32_t));
    if (!dist || !queue) {
        fprintf(stderr, "메모리 할당 실패\n");
        exit(1);
    }
    memset(dist, 0xFF, distBytes);          /* 모든 칸을 UNVISITED(0xF)로 */

    long count[16] = {0};
    size_t head = 0, tail = 0;
    int maxDepth = 0;

    /* 맞춰진 상태: 항등 순열(순위 0), 방향 모두 0 → 인덱스 0 */
    uint32_t start = 0;
    nib_set(dist, start, 0);
    queue[tail++] = start;
    count[0] = 1;

    while (head < tail) {
        uint32_t s = queue[head++];
        int d = nib_get(dist, s);
        int p = s / NORI;
        int o = s % NORI;

        for (int m = 0; m < NMOVE; m++) {
            int pp = p, oo = o;
            for (int k = 1; k <= 3; k++) {          /* 90, 180, 270도 */
                pp = permMove[pp][m];
                oo = oriMove[oo][m];
                if (!htm && k == 2) continue;       /* QTM에서는 180도 제외 */

                uint32_t t = (uint32_t)pp * NORI + (uint32_t)oo;
                if (nib_get(dist, t) == UNVISITED) {
                    if (d + 1 >= UNVISITED) {
                        fprintf(stderr, "거리가 4비트를 넘었습니다\n");
                        exit(1);
                    }
                    nib_set(dist, t, d + 1);
                    queue[tail++] = t;
                    count[d + 1]++;
                    if (d + 1 > maxDepth) maxDepth = d + 1;
                }
            }
        }
    }

    printf("=== %s ===\n", htm ? "HTM (180도도 1회)" : "QTM (90도만 1회)");
    long total = 0;
    for (int d = 0; d <= maxDepth; d++) {
        printf("거리 %2d: %10ld\n", d, count[d]);
        total += count[d];
    }
    printf("전체 상태 수: %ld (%s)\n", total,
           total == NSTATE ? "3,674,160과 일치" : "불일치!");
    printf("신의 수: %d\n", maxDepth);
    printf("거리/방문 배열 메모리: %zu바이트\n\n", distBytes);

    free(dist);
    free(queue);
}

int main(void)
{
    build_tables();

    size_t tableBytes = sizeof(permMove) + sizeof(oriMove);
    size_t distBytes  = (NSTATE + 1) / 2;
    printf("이동표 %zu바이트 + 거리 배열 %zu바이트 = %zu바이트 (한도 4,194,304)\n\n",
           tableBytes, distBytes, tableBytes + distBytes);

    bfs(0);   /* QTM */
    bfs(1);   /* HTM */
    return 0;
}
```

컴파일은 `gcc -O2 -std=c99 cube2.c -o cube2` 정도면 됩니다. 이동표 덕분에 BFS 한 번이 1초 안팎으로 끝납니다.

## 예상 결과

알려진 결과와 비교해 보시면 됩니다.

**QTM (90도만 1회) → 신의 수 14**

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

**HTM (180도도 1회) → 신의 수 11**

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

두 표 모두 합계가 3,674,160입니다.

## 참고

- 이동 정의(`mvCp`, `mvCo`)가 하나라도 틀리면 상태 수가 3,674,160보다 작게 나옵니다. 합계 확인이 곧 모델 검증 역할을 합니다.
- 메모리를 더 줄이고 싶다면 거리를 "mod 3"으로 2비트만 저장하는 기법도 있습니다(약 0.9MB). 대신 거리 분포를 세려면 층별로 따로 세어야 해서 코드가 조금 복잡해집니다. 4MB 조건이면 4비트 방식이 더 단순하고 안전합니다.
