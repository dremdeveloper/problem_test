지금 코드는 이미 비트마스크 백트래킹이라 알고리즘 뼈대는 좋습니다. 여기서 더 빠르게 만들 수 있는 방법은 크게 네 가지입니다.

1. **컴파일 최적화 옵션 켜기** (가장 먼저 확인할 것)
2. **좌우 대칭을 이용해 탐색량을 절반으로 줄이기**
3. **재귀 인자 줄이기** 같은 자잘한 정리
4. **멀티코어 병렬화 (OpenMP)**

참고로 N = 17의 정답은 **95,815,104**입니다. 바꾼 코드가 이 값을 내는지로 검증하면 됩니다.

---

## 1. 컴파일 옵션부터 확인하세요

`-O0`(최적화 없음, 많은 IDE의 Debug 기본값)으로 빌드하면 이런 재귀 코드는 몇 배 느려집니다.

```bash
gcc -O2 -march=native nqueen.c -o nqueen
```

`-O2`나 `-O3`에 `-march=native`를 주면 `avail & -avail` 같은 비트 연산이 CPU 명령어(BLSI 등)로 바로 바뀌어 꽤 빨라집니다. 그리고 원래 코드에는 `#include <stdio.h>`가 빠져 있으니 추가해야 합니다.

---

## 2. 좌우 대칭으로 절반만 탐색하기 (핵심)

N-Queen의 해를 좌우로 뒤집으면 역시 해가 됩니다. 그래서

- 첫 행의 퀸이 **왼쪽 절반**에 있는 해만 세고 **2배**를 하면, 오른쪽 절반에 있는 해까지 모두 센 것이 됩니다.
- N이 홀수면 첫 행 퀸이 **정가운데 열**에 오는 경우가 따로 남습니다. 이때 둘째 행 퀸은 가운데에 올 수 없으므로(같은 열), 둘째 행 퀸이 왼쪽 절반에 있는 경우만 세고 다시 2배를 하면 됩니다.

이렇게 하면 탐색량이 대략 절반으로 줄어듭니다.

```c
#include <stdio.h>

static unsigned all_cols;   /* 아래 n비트가 1 */

/* 모든 열이 차면(cols == all_cols) 마지막 행까지 놓은 것이므로 row 인자가 필요 없음 */
static long long count_from(unsigned cols, unsigned diag1, unsigned diag2)
{
    if (cols == all_cols) return 1;

    long long total = 0;
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;   /* 가장 낮은 1비트 */
        avail ^= bit;
        total += count_from(cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1);
    }
    return total;
}

static long long solve(int n)
{
    if (n == 1) return 1;

    all_cols = (1u << n) - 1;
    int half = n / 2;
    unsigned left_mask = (1u << half) - 1;   /* 왼쪽 절반 열 */
    long long total = 0;

    /* 첫 행 퀸을 왼쪽 절반에 놓는 경우 x 2 */
    for (int c = 0; c < half; c++) {
        unsigned bit = 1u << c;
        total += 2 * count_from(bit, bit << 1, bit >> 1);
    }

    /* n이 홀수일 때: 첫 행 퀸이 가운데 열 */
    if (n % 2 == 1) {
        unsigned mid = 1u << half;
        unsigned cols = mid, d1 = mid << 1, d2 = mid >> 1;
        /* 둘째 행은 왼쪽 절반만 보고 x 2 */
        unsigned avail = ~(cols | d1 | d2) & left_mask;
        while (avail) {
            unsigned bit = avail & -avail;
            avail ^= bit;
            total += 2 * count_from(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
    }
    return total;
}

int main(void)
{
    printf("%lld\n", solve(17));   /* 95815104 */
    return 0;
}
```

바뀐 점을 정리하면 이렇습니다.

- `row` 인자를 없애고 `cols == all_cols`로 종료를 판단합니다. 인자가 하나 줄어 호출 비용이 조금 줄어듭니다.
- `avail -= bit` 대신 `avail ^= bit`를 썼습니다. 결과는 같고 취향 차이 정도입니다.
- 대칭으로 첫 행(홀수면 가운데 경우의 둘째 행)을 절반만 탐색합니다.

---

## 3. 멀티코어로 병렬화하기 (OpenMP)

서로 다른 시작 배치의 탐색은 완전히 독립이라 병렬화가 아주 쉽습니다. 다만 첫 행만 나누면 N = 17에서 작업이 8~9개뿐이라 코어가 많아도 다 못 씁니다. 그래서 **첫 두 행까지 미리 놓아 본 시작 상태들을 작업 목록으로 만든 뒤** 나눠 주는 게 좋습니다.

```c
#include <stdio.h>
#include <omp.h>

static unsigned all_cols;

static long long count_from(unsigned cols, unsigned diag1, unsigned diag2)
{
    if (cols == all_cols) return 1;
    long long total = 0;
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += count_from(cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1);
    }
    return total;
}

typedef struct { unsigned cols, d1, d2; int weight; } Task;

static long long solve(int n)
{
    if (n == 1) return 1;
    all_cols = (1u << n) - 1;
    int half = n / 2;

    Task tasks[64 * 64];
    int cnt = 0;

    /* 첫 행 후보: 왼쪽 절반(가중치 2) + 홀수면 가운데(아래에서 처리) */
    for (int c = 0; c < half; c++) {
        unsigned b0 = 1u << c;
        unsigned cols = b0, d1 = b0 << 1, d2 = b0 >> 1;
        /* 둘째 행까지 펼쳐서 작업으로 등록 */
        unsigned avail = ~(cols | d1 | d2) & all_cols;
        while (avail) {
            unsigned b1 = avail & -avail;
            avail ^= b1;
            tasks[cnt++] = (Task){ cols | b1, (d1 | b1) << 1, (d2 | b1) >> 1, 2 };
        }
    }
    if (n % 2 == 1) {
        unsigned mid = 1u << half;
        unsigned cols = mid, d1 = mid << 1, d2 = mid >> 1;
        unsigned avail = ~(cols | d1 | d2) & ((1u << half) - 1);
        while (avail) {
            unsigned b1 = avail & -avail;
            avail ^= b1;
            tasks[cnt++] = (Task){ cols | b1, (d1 | b1) << 1, (d2 | b1) >> 1, 2 };
        }
    }

    long long total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int i = 0; i < cnt; i++) {
        total += tasks[i].weight * count_from(tasks[i].cols, tasks[i].d1, tasks[i].d2);
    }
    return total;
}

int main(void)
{
    printf("%lld\n", solve(17));   /* 95815104 */
    return 0;
}
```

빌드는 이렇게 합니다.

```bash
gcc -O3 -march=native -fopenmp nqueen_omp.c -o nqueen_omp
```

- `schedule(dynamic, 1)`을 쓴 이유는 시작 배치마다 남은 탐색량 차이가 커서, 먼저 끝난 스레드가 다음 작업을 가져가게 해야 코어가 고르게 일하기 때문입니다.
- 작업 개수는 N = 17에서 100개 남짓이라 8~16코어 정도는 충분히 활용됩니다.

---

## 어느 정도 빨라지나

정확한 시간은 CPU와 컴파일러에 따라 다르지만, 대략적인 기대치는 이렇습니다.

| 방법 | 원래 대비 |
|---|---|
| `-O0` → `-O2 -march=native` | 수 배 |
| 좌우 대칭 | 약 2배 |
| OpenMP (코어 수 k개) | 대략 k배에 가깝게 |

보통 `-O2`로 빌드한 원래 코드가 요즘 PC에서 몇 초 정도 걸린다면, 대칭과 병렬화를 같이 쓰면 1초 안쪽으로 떨어지는 경우가 많습니다.

## 더 가고 싶다면

- **회전/대칭 8가지를 모두 쓰는 방법**: 해를 90도 회전, 상하/좌우 반전한 8가지 변환 중 대표 해만 세고, 각 해의 대칭 성질에 따라 2/4/8배를 곱하는 방식입니다. 이론상 약 8배까지 줄지만 구현이 꽤 복잡하고, 실제 속도 이득은 좌우 대칭 하나보다 생각만큼 크지 않은 경우가 많습니다.
- **재귀를 반복문 + 스택 배열로 바꾸기**: 함수 호출 비용을 없애 조금 더 빨라질 수 있습니다. 다만 `-O2` 이상에서는 컴파일러가 이미 잘 처리해서 효과가 크지 않을 수 있으니, 바꾼 뒤 직접 시간을 재 보고 판단하는 걸 권합니다.
