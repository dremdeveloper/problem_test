지금 코드는 이미 비트마스크로 열과 두 대각선을 한 번에 검사하고 있어서, 알고리즘 자체는 꽤 빠른 편입니다. 그래서 큰 개선은 "탐색 양 자체를 줄이는 것"과 "여러 코어로 나눠 돌리는 것"에서 나옵니다. 아래 순서대로 적용하면 됩니다.

## 1. 좌우 대칭으로 탐색량 절반 줄이기 (약 2배)

N-Queen의 해는 좌우로 뒤집어도 해입니다. 그래서 첫 행의 퀸을 **왼쪽 절반 열에만** 놓고 센 다음 2를 곱하면 같은 답이 나옵니다.

- N이 짝수: 첫 행을 열 `0 ~ n/2-1`에만 두고 결과 × 2
- N이 홀수: 위와 같이 센 것 × 2에, 첫 행이 **가운데 열**인 경우를 따로 더합니다. 이때 첫 행이 가운데면 좌우 반전해도 첫 행은 그대로이므로, 두 번째 행을 왼쪽 절반에만 두고 센 뒤 × 2 하면 됩니다. (두 번째 행은 가운데 열에 올 수 없으니 왼쪽/오른쪽이 정확히 짝지어집니다.)

## 2. 마지막 행은 재귀하지 않기

마지막 행(`row == n-1`)에 오면 이미 n-1개의 열이 차 있으므로 남은 열은 많아야 1개입니다. 그 자리가 대각선에 걸리지 않으면 해 1개, 아니면 0개입니다. 그래서 마지막 행에서 한 단계 더 재귀 호출할 필요 없이 바로 `avail != 0`을 돌려주면 가장 많이 일어나는 맨 아래 호출을 통째로 없앨 수 있습니다.

## 3. OpenMP로 병렬화 (코어 수만큼)

첫 행과 두 번째 행의 위치 조합마다 서로 독립인 부분 문제가 되므로 그대로 나눠서 여러 스레드에 맡기면 됩니다. 첫 행만으로 나누면 N=17에서 작업이 8~9개뿐이라 코어 간 부하가 고르지 않기 때문에, (첫 행, 두 번째 행) 쌍으로 쪼개고 `schedule(dynamic)`을 씁니다.

## 개선한 코드

```c
#include <stdio.h>

static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

/* row행부터 끝까지 놓는 방법의 수 */
static long long solve(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;

    /* 마지막 행: 남은 열은 많아야 하나 → 놓을 수 있으면 1 */
    if (row == n - 1)
        return avail != 0;

    long long total = 0;
    while (avail) {
        unsigned bit = avail & -avail;   /* 가장 낮은 1비트 */
        avail ^= bit;
        total += solve(row + 1, cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1);
    }
    return total;
}

/* 첫 행 c0, 둘째 행 c1에 퀸을 놓았을 때의 해 개수 (충돌하면 0) */
static long long solve_from_two(int c0, int c1)
{
    unsigned b0 = 1u << c0;
    unsigned cols = b0, d1 = b0 << 1, d2 = b0 >> 1;
    unsigned b1 = 1u << c1;

    if ((cols | d1 | d2) & b1)
        return 0;
    return solve(2, cols | b1, (d1 | b1) << 1, (d2 | b1) >> 1);
}

static long long count_queens(int N)
{
    n = N;
    all_cols = (1u << n) - 1;

    if (n == 1) return 1;
    if (n <= 3) return 0;   /* 2, 3은 해가 없음 */

    int half = n / 2;
    long long left = 0;     /* 첫 행이 왼쪽 절반인 해의 개수 */
    long long middle = 0;   /* (홀수일 때) 첫 행 가운데 + 둘째 행 왼쪽 절반 */

    /* 첫 행: 왼쪽 절반 열, 둘째 행: 아무 열 */
    #pragma omp parallel for schedule(dynamic) reduction(+:left)
    for (int i = 0; i < half * n; i++) {
        left += solve_from_two(i / n, i % n);
    }

    if (n & 1) {
        /* 첫 행: 가운데 열, 둘째 행: 왼쪽 절반 열 */
        #pragma omp parallel for schedule(dynamic) reduction(+:middle)
        for (int c1 = 0; c1 < half; c1++) {
            middle += solve_from_two(half, c1);
        }
    }

    return left * 2 + middle * 2;
}

int main(void)
{
    printf("%lld\n", count_queens(17));
    return 0;
}
```

컴파일은 최적화 옵션과 OpenMP를 켜서 하세요.

```bash
gcc -O3 -march=native -fopenmp nqueen.c -o nqueen
./nqueen
```

`-fopenmp`를 빼도 `#pragma`가 무시될 뿐 단일 스레드로 똑같이 동작합니다. 원래 코드도 `-O0`으로 돌리고 있었다면 `-O2`/`-O3`만 켜도 체감이 꽤 클 겁니다. 그리고 원래 코드에는 `#include <stdio.h>`가 빠져 있어서 그것도 넣었습니다.

N = 17의 정답은 **95,815,104**이니, 결과가 이 값과 같은지로 바뀐 코드가 맞는지 확인하면 됩니다.

## 얼마나 빨라지나

- 좌우 대칭: 탐색 노드가 거의 절반이라 약 2배
- 마지막 행 처리: 맨 아래 호출이 사라져서 추가로 수십 % 정도
- OpenMP: 대략 물리 코어 수에 비례 (8코어면 6~8배 정도)

합치면 일반적인 멀티코어 PC에서 원래 코드보다 열 배 이상 빨라지는 걸 기대할 수 있습니다. 정확한 수치는 CPU에 따라 다르니 `time ./nqueen`으로 직접 비교해 보세요.

## 더 줄이고 싶다면

좌우 대칭만이 아니라 회전과 상하 반전까지 합친 8가지 대칭을 모두 쓰면 이론상 탐색량을 1/8 가까이 줄일 수 있습니다. 다만 각 해가 대칭으로 몇 개의 서로 다른 해를 만드는지(1, 2, 4, 8개 중 몇 개인지) 따져서 가중치를 매겨야 해서 코드가 훨씬 복잡해집니다. 보통은 위의 좌우 대칭 + 병렬화만으로 N = 17은 충분히 빠르게 나옵니다.
