지금 코드는 이미 비트마스크 백트래킹이라 알고리즘 뼈대는 좋습니다. 여기서 속도를 더 끌어올릴 수 있는 방법을 효과가 큰 순서대로 정리하겠습니다.

## 1. 먼저 확인할 것: 컴파일 옵션

최적화 옵션 없이 컴파일했다면 그것만으로도 몇 배 차이가 납니다.

```bash
gcc -O2 -march=native nqueen.c -o nqueen
```

참고로 원본 코드에는 `#include <stdio.h>`가 빠져 있어서 `printf` 경고(또는 오류)가 날 수 있습니다.

## 2. 좌우 대칭 이용하기 (약 2배)

N-Queen 해는 좌우로 뒤집어도 여전히 해입니다. 그래서 첫 번째 행의 퀸을 **왼쪽 절반 열에만** 놓고 센 다음 2를 곱하면 됩니다.

N이 홀수일 때는 가운데 열이 따로 남는데, 이 경우에도 한 번 더 대칭을 쓸 수 있습니다. 첫 행이 가운데에 있으면 두 번째 행 퀸은 가운데에 올 수 없으므로(같은 열), 두 번째 행을 왼쪽 절반에만 놓고 2를 곱하면 됩니다.

## 3. 마지막 행은 재귀 호출 없이 끝내기

마지막 행(`row == n - 1`)에 왔을 때는 이미 n-1개의 열이 차 있으므로 놓을 수 있는 자리는 많아야 하나입니다. 그래서 `avail`이 0인지 아닌지만 보면 되고, 재귀를 한 단계 덜 내려갑니다. 호출 횟수가 가장 많은 단계를 통째로 없애는 것이라 체감 효과가 꽤 있습니다.

## 개선된 코드 (단일 스레드)

```c
#include <stdio.h>

static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;

    /* 마지막 행: 남은 자리는 0개 또는 1개뿐 */
    if (row == n - 1)
        return avail != 0;

    long long total = 0;
    while (avail) {
        unsigned bit = avail & -avail;   /* 가장 낮은 1비트 */
        avail ^= bit;
        total += count_from(row + 1, cols | bit,
                            (diag1 | bit) << 1,
                            (diag2 | bit) >> 1);
    }
    return total;
}

static long long solve(void)
{
    if (n == 1) return 1;

    int half = n / 2;
    long long total = 0;

    /* 첫 행을 왼쪽 절반(열 0 ~ half-1)에만 놓고 2배 */
    for (int c = 0; c < half; c++) {
        unsigned bit = 1u << c;
        total += count_from(1, bit, bit << 1, bit >> 1);
    }
    total *= 2;

    /* n이 홀수면 첫 행 가운데 열을 따로 처리 */
    if (n % 2 == 1) {
        unsigned mid = 1u << half;
        unsigned cols = mid, d1 = mid << 1, d2 = mid >> 1;
        unsigned left_half = (1u << half) - 1;

        /* 두 번째 행도 왼쪽 절반에만 놓고 2배 */
        unsigned avail = ~(cols | d1 | d2) & left_half;
        long long sub = 0;
        while (avail) {
            unsigned bit = avail & -avail;
            avail ^= bit;
            sub += count_from(2, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
        total += sub * 2;
    }
    return total;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;
    printf("%lld\n", solve());   /* N = 17 이면 95815104 */
    return 0;
}
```

이것만으로도 원본 대비 대략 2배 이상 빨라질 것으로 예상합니다.

## 4. 멀티코어 쓰기 (OpenMP)

탐색 가지가 서로 독립적이라 병렬화가 아주 쉽습니다. 첫 두 행의 배치를 작업 단위로 쪼개 여러 코어에 나눠 주면 코어 수에 거의 비례해서 빨라집니다. 첫 행만으로 나누면 작업이 8~9개밖에 안 돼서 코어가 놀 수 있으니, 두 행까지 쪼개서 작업 수를 늘리는 게 좋습니다.

```c
#include <stdio.h>
#include <omp.h>

static int n;
static unsigned int all_cols;

static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;
    if (row == n - 1)
        return avail != 0;

    long long total = 0;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += count_from(row + 1, cols | bit,
                            (diag1 | bit) << 1,
                            (diag2 | bit) >> 1);
    }
    return total;
}

/* 첫 행 c0, 둘째 행 c1 에 퀸을 놓은 경우의 해 개수 (충돌하면 0) */
static long long count_pair(int c0, int c1)
{
    unsigned b0 = 1u << c0;
    unsigned cols = b0, d1 = b0 << 1, d2 = b0 >> 1;
    unsigned avail = ~(cols | d1 | d2) & all_cols;
    unsigned b1 = 1u << c1;
    if (!(avail & b1)) return 0;
    return count_from(2, cols | b1, (d1 | b1) << 1, (d2 | b1) >> 1);
}

static long long solve(void)
{
    if (n < 4) {               /* 작은 n은 그냥 계산 */
        return count_from(0, 0, 0, 0) ;
    }

    int half = n / 2;
    long long left = 0, middle = 0;

    /* 첫 행 왼쪽 절반 × 둘째 행 전체 */
    #pragma omp parallel for collapse(2) schedule(dynamic) reduction(+:left)
    for (int c0 = 0; c0 < half; c0++)
        for (int c1 = 0; c1 < n; c1++)
            left += count_pair(c0, c1);

    /* n이 홀수: 첫 행 가운데 × 둘째 행 왼쪽 절반 */
    if (n % 2 == 1) {
        #pragma omp parallel for schedule(dynamic) reduction(+:middle)
        for (int c1 = 0; c1 < half; c1++)
            middle += count_pair(half, c1);
    }

    return 2 * left + 2 * middle;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;
    printf("%lld\n", solve());
    return 0;
}
```

컴파일은 이렇게 합니다.

```bash
gcc -O2 -march=native -fopenmp nqueen_omp.c -o nqueen_omp
```

(작은 n 분기에서 `count_from(0, ...)`을 그대로 쓰는데, n = 1일 때는 `row == n - 1`에서 바로 1을 돌려주므로 문제없습니다.)

## 정리

| 방법 | 기대 효과 |
|---|---|
| `-O2` 이상으로 컴파일 | 최적화 없이 돌렸다면 수 배 |
| 좌우 대칭 | 약 2배 |
| 마지막 행 재귀 생략 | 수십 % |
| OpenMP 병렬화 | 코어 수에 거의 비례 |

더 나아가면 회전·반사 8가지 대칭을 모두 쓰는 방식(대칭 클래스별로 세어 가중치를 곱하는 방식)으로 약 8배 가까이 줄일 수도 있지만, 구현이 훨씬 까다로워서 위의 좌우 대칭 + 병렬화 조합이 노력 대비 효과가 가장 좋습니다. N = 17 정도라면 위 코드로 일반적인 멀티코어 PC에서 몇 초 안쪽으로 나올 것입니다.

참고로 N = 17의 정답은 **95,815,104**이니 결과 확인용으로 쓰시면 됩니다.
