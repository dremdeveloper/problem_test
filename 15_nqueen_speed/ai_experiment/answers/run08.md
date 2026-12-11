지금 코드도 비트마스크 백트래킹이라 기본 구조는 이미 좋습니다. 여기서 더 빠르게 만들 수 있는 방법은 크게 네 가지입니다.

1. **좌우 대칭 이용**: 모든 해는 좌우로 뒤집어도 해입니다. 그래서 첫 행의 퀸을 왼쪽 절반에만 놓고 센 뒤 2를 곱하면 탐색량이 거의 절반으로 줄어듭니다. N이 홀수면 첫 행 가운데 열만 따로 처리합니다(이때는 둘째 행을 왼쪽 절반에만 놓고 2를 곱합니다).
2. **마지막 행은 재귀하지 않기**: 마지막 행에 도달했을 때 남은 열은 딱 하나이므로, 놓을 수 있는지(`avail != 0`)만 보면 됩니다. 재귀 호출 한 단계가 통째로 사라집니다.
3. **멀티스레드(OpenMP)**: 첫 두 행의 배치를 작업 단위로 나눠 코어마다 나눠 돌립니다. 코어 수에 거의 비례해서 빨라집니다.
4. **컴파일 옵션**: `-O2` 이상, 가능하면 `-O3 -march=native`로 컴파일하세요. 최적화 없이(`-O0`) 돌리고 있었다면 이것만으로도 차이가 큽니다.

참고로 원래 코드에는 `#include <stdio.h>`가 빠져 있습니다.

## 1단계: 단일 스레드 개선 버전 (대칭 + 마지막 행 처리)

```c
#include <stdio.h>

static unsigned all_cols;   /* 아래 n비트가 1 */

/* rows_left: 앞으로 채워야 할 행 수 */
static long long solve(int rows_left, unsigned cols, unsigned d1, unsigned d2)
{
    unsigned avail = ~(cols | d1 | d2) & all_cols;

    /* 마지막 행: 비어 있는 열은 하나뿐이므로 놓을 수 있는지만 확인 */
    if (rows_left == 1)
        return avail != 0;

    long long total = 0;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += solve(rows_left - 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

static long long count_queens(int n)
{
    if (n == 1) return 1;

    all_cols = (1u << n) - 1;
    unsigned half = (1u << (n / 2)) - 1;   /* 왼쪽 절반 열 */
    long long total = 0;

    /* 첫 행을 왼쪽 절반에만 놓고 x2 */
    unsigned avail = half;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += solve(n - 1, bit, bit << 1, bit >> 1);
    }
    total *= 2;

    /* N이 홀수면 첫 행 가운데 열을 따로 처리:
       둘째 행을 왼쪽 절반에만 놓고 x2 */
    if (n & 1) {
        unsigned mid = 1u << (n / 2);
        unsigned cols = mid, d1 = mid << 1, d2 = mid >> 1;
        unsigned a = ~(cols | d1 | d2) & half;
        long long sub = 0;
        while (a) {
            unsigned bit = a & -a;
            a ^= bit;
            sub += solve(n - 2, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
        total += sub * 2;
    }
    return total;
}

int main(void)
{
    int n = 17;
    printf("%lld\n", count_queens(n));   /* N=17이면 95815104 */
    return 0;
}
```

컴파일:

```
gcc -O3 -march=native nqueen.c -o nqueen
```

대칭으로 탐색량이 약 절반, 마지막 행 처리로 함수 호출 수가 추가로 줄어서 원래 코드보다 대략 2배 이상 빨라질 것으로 예상합니다(정확한 수치는 CPU와 컴파일러에 따라 다릅니다).

## 2단계: OpenMP로 병렬화

더 줄이고 싶다면 여러 코어를 쓰는 게 가장 효과가 큽니다. 첫 행 하나만으로 나누면 N=17에서 작업이 8~9개뿐이라 코어별 부하가 고르지 않으므로, **첫 두 행의 배치**를 작업 단위로 만들어 나눕니다.

```c
#include <stdio.h>
#include <stdlib.h>

static unsigned all_cols;

static long long solve(int rows_left, unsigned cols, unsigned d1, unsigned d2)
{
    unsigned avail = ~(cols | d1 | d2) & all_cols;
    if (rows_left == 1)
        return avail != 0;

    long long total = 0;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += solve(rows_left - 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

typedef struct {
    unsigned cols, d1, d2;   /* 두 행을 놓은 뒤의 상태 */
} Task;

/* 첫 행에 first_bit를 놓고, 둘째 행 후보(row1_mask 안에서)를 작업으로 추가 */
static int add_tasks(Task *tasks, int cnt, unsigned first_bit, unsigned row1_mask)
{
    unsigned cols = first_bit, d1 = first_bit << 1, d2 = first_bit >> 1;
    unsigned a = ~(cols | d1 | d2) & row1_mask;
    while (a) {
        unsigned bit = a & -a;
        a ^= bit;
        tasks[cnt].cols = cols | bit;
        tasks[cnt].d1   = (d1 | bit) << 1;
        tasks[cnt].d2   = (d2 | bit) >> 1;
        cnt++;
    }
    return cnt;
}

static long long count_queens(int n)   /* n >= 4 가정 */
{
    all_cols = (1u << n) - 1;
    unsigned half = (1u << (n / 2)) - 1;

    Task *tasks = malloc(sizeof(Task) * n * n);
    int cnt = 0;

    /* 첫 행 왼쪽 절반 × 둘째 행 전체 */
    for (unsigned a = half; a; ) {
        unsigned bit = a & -a;
        a ^= bit;
        cnt = add_tasks(tasks, cnt, bit, all_cols);
    }
    /* 홀수면 첫 행 가운데 × 둘째 행 왼쪽 절반 */
    if (n & 1)
        cnt = add_tasks(tasks, cnt, 1u << (n / 2), half);

    /* 위 두 경우 모두 대칭이라 결과에 x2 */
    long long total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int i = 0; i < cnt; i++)
        total += solve(n - 2, tasks[i].cols, tasks[i].d1, tasks[i].d2);

    free(tasks);
    return total * 2;
}

int main(void)
{
    int n = 17;
    printf("%lld\n", count_queens(n));   /* 95815104 */
    return 0;
}
```

컴파일:

```
gcc -O3 -march=native -fopenmp nqueen_omp.c -o nqueen_omp
```

`schedule(dynamic, 1)`은 작업마다 탐색량이 달라서 넣었습니다. 먼저 끝난 스레드가 남은 작업을 바로 가져가므로 코어가 놀지 않습니다. 8코어라면 1단계 버전보다 대략 6~8배 정도 빨라지는 것을 기대할 수 있습니다.

## 정리

| 방법 | 효과 |
|---|---|
| `-O3 -march=native` | 최적화 없이 돌렸다면 가장 먼저 할 일 |
| 좌우 대칭 | 탐색량 약 1/2 |
| 마지막 행 재귀 생략 | 함수 호출 한 단계 감소 |
| OpenMP 병렬화 | 코어 수에 비례 |

결과가 맞는지 확인할 때는 알려진 값과 비교해 보세요. N=8은 92, N=12는 14200, N=16은 14772512, N=17은 95815104입니다.
