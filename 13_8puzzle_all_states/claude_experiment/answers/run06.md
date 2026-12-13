8-퍼즐 전체 상태 공간을 목표 배치에서 거꾸로 BFS 하는 코드를 1MB 안에 맞춰 짜 보겠습니다. 먼저 메모리 계산부터 하는 게 좋습니다.

## 메모리 계산

- 배치는 0~8(0이 빈칸)의 순열이므로 전체 9! = **362,880**가지입니다.
- 순열을 0 ~ 362,879 사이의 정수 하나로 바꾸는 **순열 순위(Lehmer code, 팩토리얼 진법)** 를 쓰면, 배열 인덱스가 곧 상태가 됩니다. 해시 테이블이 필요 없습니다.
- 거리는 최대 31이므로 1바이트(`uint8_t`)면 충분합니다. 362,880바이트(약 354KB)입니다.
- **방문 기록은 거리 배열에 합칩니다.** 아직 방문하지 않은 상태는 `0xFF`로 표시하면 별도의 방문 배열이 필요 없습니다.

문제는 탐색 대기열입니다. 순위를 `uint32_t` 큐에 넣으면 최악의 경우 362,880 × 4바이트 = 약 1.45MB가 되어 그것만으로 1MB를 넘습니다. 그래서 이 코드는 **큐를 따로 두지 않고 거리 배열 자체를 대기열로 씁니다.** 거리 d 단계에서는 배열 전체를 훑으면서 `dist[i] == d`인 상태만 꺼내 이웃을 펼치고, 새로 찾은 상태에는 d+1을 기록합니다. 이렇게 하면 "거리가 d인 상태들"이 곧 BFS의 현재 레벨(프런티어)이 됩니다. 레벨이 31개 정도라 배열을 32번 훑어도 약 1,100만 번 비교라서 순식간에 끝납니다.

결과적으로 방문 기록 + 거리 + 대기열을 합친 메모리는 **거리 배열 362,880바이트 + 거리별 개수 배열 몇백 바이트**로, 1MB의 약 35% 수준입니다.

## 코드

```c
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define N         9          /* 칸 수 */
#define NSTATES   362880     /* 9! */
#define UNVISITED 0xFF
#define MAXD      64

/* dist[r] : 순위 r인 배치의 목표까지 최소 이동 수 (UNVISITED면 아직 미방문)
   → 방문 기록, 거리 저장, 탐색 대기열(레벨)을 이 배열 하나로 처리 */
static uint8_t dist[NSTATES];

/* fact[i] = (8 - i)! */
static const int fact[N] = { 40320, 5040, 720, 120, 24, 6, 2, 1, 1 };

/* 순열 -> 순위 (0 ~ 9!-1) */
static int rank_perm(const int *p)
{
    int r = 0;
    for (int i = 0; i < N; i++) {
        int smaller = 0;
        for (int j = i + 1; j < N; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * fact[i];
    }
    return r;
}

/* 순위 -> 순열 */
static void unrank_perm(int r, int *p)
{
    int used[N] = { 0 };
    for (int i = 0; i < N; i++) {
        int k = r / fact[i];
        r %= fact[i];
        for (int v = 0; v < N; v++) {
            if (used[v]) continue;
            if (k == 0) { p[i] = v; used[v] = 1; break; }
            k--;
        }
    }
}

static void print_board(const int *p)
{
    for (int i = 0; i < N; i++) {
        if (p[i] == 0) printf("  _");
        else           printf("%3d", p[i]);
        if (i % 3 == 2) printf("\n");
    }
}

int main(void)
{
    static const int dr[4] = { -1, 1, 0, 0 };
    static const int dc[4] = { 0, 0, -1, 1 };
    long count[MAXD] = { 0 };
    int p[N];

    memset(dist, UNVISITED, sizeof dist);

    /* 목표 배치: 1 2 3 / 4 5 6 / 7 8 _ (0이 빈칸) */
    int goal[N] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
    dist[rank_perm(goal)] = 0;
    count[0] = 1;

    int d = 0;
    for (;;) {
        long found = 0;

        /* 거리가 d인 상태 = 현재 BFS 레벨 */
        for (int r = 0; r < NSTATES; r++) {
            if (dist[r] != d) continue;

            unrank_perm(r, p);

            int b = 0;                     /* 빈칸 위치 */
            while (p[b] != 0) b++;
            int br = b / 3, bc = b % 3;

            for (int k = 0; k < 4; k++) {
                int nr = br + dr[k], nc = bc + dc[k];
                if (nr < 0 || nr > 2 || nc < 0 || nc > 2) continue;
                int nb = nr * 3 + nc;

                /* 빈칸과 이웃 조각 교환 */
                p[b] = p[nb]; p[nb] = 0;

                int nrank = rank_perm(p);
                if (dist[nrank] == UNVISITED) {
                    dist[nrank] = (uint8_t)(d + 1);
                    found++;
                }

                /* 원래대로 되돌리기 */
                p[nb] = p[b]; p[b] = 0;
            }
        }

        if (found == 0) break;     /* 더 이상 새 상태가 없으면 종료 */
        d++;
        count[d] = found;
    }

    int maxd = d;

    /* 거리별 배치 수 표 */
    long total = 0;
    printf("거리 | 배치 수\n");
    printf("-----+---------\n");
    for (int i = 0; i <= maxd; i++) {
        printf("%4d | %7ld\n", i, count[i]);
        total += count[i];
    }
    printf("-----+---------\n");
    printf("합계 | %7ld  (전체 순열 %d개 중)\n\n", total, NSTATES);

    /* 가장 멀리 떨어진 배치들 출력 */
    printf("가장 많이 움직여야 풀리는 배치 (%d번 이동):\n\n", maxd);
    for (int r = 0; r < NSTATES; r++) {
        if (dist[r] == maxd) {
            unrank_perm(r, p);
            print_board(p);
            printf("\n");
        }
    }

    printf("사용 메모리(거리/방문/대기열 겸용 배열): %zu 바이트\n", sizeof dist);
    return 0;
}
```

컴파일과 실행은 이렇게 하면 됩니다.

```
gcc -O2 -std=c99 -o puzzle8 puzzle8.c
./puzzle8
```

## 동작 방식 정리

1. **상태 번호 매기기**: `rank_perm`은 각 자리에 대해 "뒤쪽에 나보다 작은 수가 몇 개인지"를 세어 팩토리얼 진법으로 더합니다. 예를 들어 `0 1 2 3 4 5 6 7 8`은 0번, `8 7 6 5 4 3 2 1 0`은 362,879번이 됩니다. `unrank_perm`은 그 반대 변환입니다.
2. **거꾸로 BFS**: 8-퍼즐의 이동은 되돌릴 수 있으므로, 목표에서 출발해 퍼진 거리가 곧 "그 배치에서 목표까지의 최소 이동 수"입니다.
3. **레벨 단위 탐색**: 큐 대신 `dist[r] == d`인 상태를 모두 펼쳐서 `d+1`을 채웁니다. 같은 레벨을 훑는 도중 새로 기록되는 값은 `d+1`이라 이번 스캔에서 다시 꺼내지지 않습니다.
4. 새 상태가 하나도 나오지 않으면 탐색이 끝나고, 그때의 `d`가 최대 거리입니다.

## 예상 결과

실행해 보면 대략 다음과 같이 나와야 합니다(제가 직접 돌려 본 값은 아니고, 이 목표 배치에 대해 알려진 값입니다).

- 도달 가능한 배치는 **181,440개**로, 전체 9!의 정확히 절반입니다. 8-퍼즐은 순열의 홀짝성(반전 수의 짝/홀)이 이동해도 바뀌지 않기 때문에, 나머지 절반은 아무리 움직여도 목표에 도달할 수 없습니다. 그래서 `dist`가 끝까지 `0xFF`로 남는 칸이 181,440개 있습니다.
- 최대 거리는 **31**이고, 그 거리에 있는 배치는 **2개**입니다.

```
  8  6  7          6  4  7
  2  5  4          8  5  _
  3  _  1          3  2  1
```

거리별 개수는 0에서 1개, 1에서 2개, 2에서 4개, … 식으로 늘어나다가 20번대 중반에 2만 개 남짓으로 가장 많아지고, 다시 줄어서 31에서 2개로 끝나는 모양이 됩니다.

## 참고: 꼭 큐를 쓰고 싶다면

- 거리 배열을 4비트로 줄이면(최대 31이 아니라 0~15만 담을 수 있어서 그대로는 안 되고, "거리 mod 3"만 저장하는 트릭을 쓰면 2비트도 가능합니다) 거리 배열은 줄지만, `uint32_t` 큐 1.45MB는 여전히 문제입니다.
- 현실적인 대안은 **현재 레벨 비트셋 + 다음 레벨 비트셋**(각 362,880비트 = 45,360바이트)을 큐 대신 쓰는 것입니다. 거리 배열과 합쳐도 약 450KB라 1MB 안에 들어가고, `dist[r] == d` 비교 대신 비트를 확인한다는 점만 다릅니다.
- 원형 큐(ring buffer)를 써서 동시에 들어 있는 원소 수만큼만 잡는 방법도 있지만, 한 번에 큐에 들어가는 최대 개수를 미리 정확히 알아야 크기를 정할 수 있어서, 1MB 제한을 확실히 지키려면 위 코드처럼 거리 배열을 레벨로 훑는 방식이 가장 안전합니다.
