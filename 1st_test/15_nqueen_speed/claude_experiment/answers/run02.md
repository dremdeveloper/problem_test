지금 코드도 비트마스크를 쓰고 있어서 기본 구조는 이미 꽤 빠른 편입니다. 여기서 더 줄일 수 있는 부분은 크게 네 가지입니다.

1. **좌우 대칭 이용 (약 2배)**
   해 하나를 좌우로 뒤집으면 다른 해가 됩니다. 그래서 첫 행의 퀸을 왼쪽 절반 열에만 놓고 센 뒤 2를 곱하면 됩니다. n이 홀수면 첫 행 퀸이 가운데 열에 오는 경우가 따로 남는데, 이때는 두 번째 행 퀸을 왼쪽 절반에만 놓고 센 뒤 2를 곱합니다. 두 번째 행은 가운데 열에 올 수 없으므로 빠지는 경우가 없습니다.

2. **마지막 행은 재귀하지 않기**
   마지막 행에 오면 열이 하나밖에 남지 않으므로, 놓을 수 있는 칸이 있는지만 보면 됩니다. 재귀 호출이 가장 많이 일어나는 맨 아래 단계 하나를 통째로 없애는 효과가 있습니다.

3. **멀티스레드 (코어 수만큼)**
   첫 두 행의 배치마다 그 아래 탐색은 서로 독립적이므로, OpenMP로 나눠서 돌리면 코어 수에 가깝게 빨라집니다. 첫 행만으로 나누면 작업이 8~9개뿐이라 부하가 고르지 않아서, 두 행 조합 단위로 잘게 나누고 `schedule(dynamic)`을 씁니다.

4. **컴파일 옵션**
   `-O0`(기본값)으로 빌드하고 있었다면 `-O2`나 `-O3`만 줘도 차이가 큽니다. 가능하면 `-march=native`도 붙이세요.

참고로 원래 코드에는 `#include <stdio.h>`가 빠져 있어서 함께 넣었습니다.

## 단일 스레드 버전 (대칭 + 마지막 행 처리)

```c
#include <stdio.h>

static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;

    /* 마지막 행: 남은 열은 하나뿐이므로 놓을 수 있는지만 확인 */
    if (row == n - 1) return avail != 0;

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

static long long solve(void)
{
    if (n == 1) return 1;

    int half = n / 2;
    long long total = 0;

    /* 1) 첫 행 퀸을 왼쪽 절반(열 0 ~ half-1)에만 두고 센 뒤 2배 */
    for (int c = 0; c < half; c++) {
        unsigned bit = 1u << c;
        total += count_from(1, bit, bit << 1, bit >> 1);
    }
    total *= 2;

    /* 2) n이 홀수면 첫 행 퀸이 가운데 열인 경우:
          두 번째 행 퀸을 왼쪽 절반에만 두고 센 뒤 2배 */
    if (n % 2 == 1) {
        unsigned mid = 1u << half;
        unsigned d1 = mid << 1, d2 = mid >> 1;
        unsigned avail = ~(mid | d1 | d2) & ((1u << half) - 1);
        long long sub = 0;
        while (avail) {
            unsigned bit = avail & -avail;
            avail ^= bit;
            sub += count_from(2, mid | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
        total += sub * 2;
    }
    return total;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;
    printf("%lld\n", solve());
    return 0;
}
```

빌드:

```
gcc -O3 -march=native nqueen.c -o nqueen
```

## 멀티스레드 버전 (OpenMP)

`count_from`은 위와 같고, `solve`만 바꿉니다. 첫 행(왼쪽 절반)과 두 번째 행의 조합 하나하나를 작업 단위로 삼아 스레드에 나눠 줍니다.

```c
#include <stdio.h>

static int n;
static unsigned int all_cols;

static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;
    if (row == n - 1) return avail != 0;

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

static long long solve(void)
{
    if (n == 1) return 1;
    if (n == 2 || n == 3) return 0;

    int half = n / 2;
    long long total = 0;

    /* 첫 행 = 왼쪽 절반의 열 c1, 두 번째 행 = 열 c2 인 조합을 병렬로 */
    #pragma omp parallel for schedule(dynamic) reduction(+:total)
    for (int t = 0; t < half * n; t++) {
        int c1 = t / n, c2 = t % n;
        unsigned b1 = 1u << c1;
        unsigned d1 = b1 << 1, d2 = b1 >> 1;
        unsigned b2 = 1u << c2;
        if (b2 & (b1 | d1 | d2)) continue;          /* 두 번째 행에 못 놓는 칸 */
        total += count_from(2, b1 | b2, (d1 | b2) << 1, (d2 | b2) >> 1);
    }
    total *= 2;

    /* n이 홀수: 첫 행 가운데, 두 번째 행은 왼쪽 절반만 보고 2배 */
    if (n % 2 == 1) {
        unsigned mid = 1u << half;
        unsigned d1 = mid << 1, d2 = mid >> 1;
        long long sub = 0;

        #pragma omp parallel for schedule(dynamic) reduction(+:sub)
        for (int c2 = 0; c2 < half; c2++) {
            unsigned b2 = 1u << c2;
            if (b2 & (mid | d1 | d2)) continue;
            sub += count_from(2, mid | b2, (d1 | b2) << 1, (d2 | b2) >> 1);
        }
        total += sub * 2;
    }
    return total;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;
    printf("%lld\n", solve());
    return 0;
}
```

빌드:

```
gcc -O3 -march=native -fopenmp nqueen_omp.c -o nqueen_omp
```

N = 17의 정답은 **95,815,104**이므로 출력이 이 값과 같은지 확인해 보세요.

## 얼마나 빨라지나

- 대칭 이용: 탐색량이 거의 절반이 되므로 약 2배
- 마지막 행 처리: 함수 호출 수가 줄어서 추가로 몇십 % 정도
- OpenMP: 물리 코어 수에 가깝게 (8코어면 대략 6~8배)
- `-O0`에서 `-O3`로 바꾸는 것만으로도 몇 배 차이가 나는 경우가 많습니다

이보다 더 줄이려면 상하 대칭과 90도 회전 대칭까지 써서 서로 다른 모양(기본 해)만 세고 배수를 곱하는 방법이 있는데, 구현이 훨씬 복잡해지고 얻는 이득은 대략 2~4배 정도입니다. N = 17 정도라면 위의 좌우 대칭 + 멀티스레드 조합으로 충분히 빨라질 것입니다.
