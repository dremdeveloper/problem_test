지금 코드는 비트마스크 백트래킹이라 알고리즘 자체는 이미 꽤 좋은 편입니다. 여기서 더 빠르게 만들려면 크게 세 가지를 적용하면 됩니다.

## 1. 좌우 대칭으로 탐색량 절반 줄이기

N-Queen의 해는 좌우로 뒤집어도 여전히 해입니다. 그래서 첫 번째 행의 퀸을 **왼쪽 절반 열에만** 놓고 센 다음 2배를 하면 됩니다.

- N이 짝수: 첫 행 열 0 ~ N/2-1 만 탐색하고 결과 × 2
- N이 홀수: 위와 같이 하고, 가운데 열(N/2)에 놓은 경우는 따로 한 번 세서 그대로 더함 (가운데 열 해는 좌우 반전해도 가운데 열이라 2배 하면 안 됩니다)

이것만으로 실행 시간이 거의 절반이 됩니다.

## 2. 재귀 인자 줄이기

`row` 인자 없이 `cols == all_cols`(모든 열이 채워짐)로 종료를 판단하면 인자가 하나 줄고, `n`을 전역에서 읽을 필요도 없어집니다. 큰 차이는 아니지만 호출 횟수가 수억 번이라 조금은 도움이 됩니다.

## 3. 멀티코어 병렬화 (OpenMP)

첫 행과 두 번째 행의 퀸 위치 조합은 서로 독립적인 부분 문제라서 스레드에 나눠 주기 좋습니다. 첫 행만으로 나누면 작업이 8~9개뿐이라 코어 사이 부하가 고르지 않으므로, 첫 두 행 조합으로 쪼개서 `schedule(dynamic)`으로 분배합니다.

## 개선된 코드

```c
#include <stdio.h>

static unsigned int all_cols;   /* 아래 n비트가 1 */

/* 남은 행에 퀸을 놓는 경우의 수 */
static long long solve(unsigned cols, unsigned d1, unsigned d2)
{
    if (cols == all_cols) return 1;

    long long total = 0;
    unsigned avail = ~(cols | d1 | d2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        total += solve(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

int main(void)
{
    int n = 17;
    all_cols = (1u << n) - 1;

    if (n == 1) {               /* 1x1은 따로 처리 */
        printf("1\n");
        return 0;
    }

    int half = n / 2;
    int first_cols = half + (n & 1);      /* 첫 행에서 볼 열 개수 */
    int tasks = first_cols * n;           /* (첫 행 열, 둘째 행 열) 조합 수 */
    long long total = 0;

    #pragma omp parallel for reduction(+:total) schedule(dynamic, 1)
    for (int t = 0; t < tasks; t++) {
        int c1 = t / n;
        int c2 = t % n;

        /* 첫 번째 행 */
        unsigned b1 = 1u << c1;
        unsigned cols = b1;
        unsigned d1 = b1 << 1;
        unsigned d2 = b1 >> 1;

        /* 두 번째 행: 첫 행과 충돌하면 건너뜀 */
        unsigned b2 = 1u << c2;
        unsigned avail = ~(cols | d1 | d2) & all_cols;
        if (!(avail & b2)) continue;

        long long cnt = solve(cols | b2, (d1 | b2) << 1, (d2 | b2) >> 1);

        /* 왼쪽 절반은 좌우 대칭이 있으므로 2배, 홀수 N의 가운데 열은 1배 */
        total += (c1 < half) ? 2 * cnt : cnt;
    }

    printf("%lld\n", total);
    return 0;
}
```

## 컴파일 방법

최적화 옵션과 OpenMP 옵션을 꼭 켜 주세요.

```bash
gcc -O2 -fopenmp nqueen.c -o nqueen
./nqueen
```

N = 17의 정답은 **95815104** 입니다. 결과가 이 값과 같은지 확인하면 됩니다.

`-fopenmp` 없이 컴파일해도 `#pragma`가 무시될 뿐 정상 동작하므로(대칭 최적화만 적용됨) 단일 스레드로도 그대로 쓸 수 있습니다.

## 기대 효과

- 대칭 이용: 약 2배
- 병렬화: 대략 코어 수에 비례 (8코어라면 6~7배 정도)
- `-O2` 최적화: 기존에 최적화 없이 컴파일했다면 이것만으로도 몇 배 빨라집니다

세 가지를 함께 적용하면 원래 코드보다 열 배 이상 빨라지는 경우가 많습니다. 더 줄이고 싶다면 상하좌우 회전까지 고려하는 8방향 대칭 기법(Somers 알고리즘 계열)이나, 재귀를 명시적 스택을 쓰는 반복문으로 바꾸는 방법도 있지만, 코드가 꽤 복잡해지므로 보통은 위 정도로 충분합니다.
