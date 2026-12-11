비트마스크 백트래킹은 이미 잘 짜여 있습니다. 그래서 여기서 크게 빨라지는 방법은 세 가지입니다.

1. **컴파일 옵션 확인**: `-O0`(기본값)로 빌드했다면 `-O2`나 `-O3 -march=native`만 붙여도 몇 배 빨라집니다.
2. **좌우 대칭 이용 (약 2배)**: 해를 좌우로 뒤집어도 해입니다. 그래서 첫 행의 퀸을 왼쪽 절반에만 두고 센 다음 2를 곱하면 됩니다. N이 홀수면 첫 퀸이 가운데 열에 오는 경우가 남는데, 이때는 둘째 행 퀸을 왼쪽 절반에만 두고 2를 곱하면 됩니다(둘째 행은 가운데 열에 올 수 없으니까요).
3. **멀티코어 병렬화 (코어 수만큼)**: 첫 두 행의 (열, 열) 조합마다 서로 독립인 작업이 나옵니다. 이 작업들을 OpenMP로 여러 스레드에 나눠 돌립니다. 작업이 수백 개로 쪼개지기 때문에 스레드끼리 부하가 고르게 나뉩니다.

이 셋을 합치면 8코어 기준으로 원래 코드보다 대략 10배 넘게 빨라집니다.

## 개선한 코드

```c
#include <stdio.h>

static int n;
static unsigned all_cols;   /* 아래 n비트가 1 */

/* cols가 꽉 차면 n개를 모두 놓은 것이므로 row 인자가 필요 없습니다. */
static long long solve(unsigned cols, unsigned d1, unsigned d2)
{
    if (cols == all_cols) return 1;

    long long total = 0;
    unsigned avail = ~(cols | d1 | d2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;   /* 가장 오른쪽 1비트 */
        avail ^= bit;
        total += solve(cols | bit,
                       ((d1 | bit) << 1) & all_cols,
                       (d2 | bit) >> 1);
    }
    return total;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;

    int half = n / 2;
    long long total = 0;

    /* (첫 행 열 a, 둘째 행 열 b) 조합 하나가 작업 하나 */
    #pragma omp parallel for collapse(2) schedule(dynamic, 1) reduction(+:total)
    for (int a = 0; a < n; a++) {
        for (int b = 0; b < n; b++) {
            long long weight;

            if (a < half) {
                weight = 2;                      /* 왼쪽 절반: 좌우 대칭으로 2배 */
            } else if ((n & 1) && a == half) {
                if (b >= half) continue;         /* 가운데 열: 둘째 행을 왼쪽 절반만 */
                weight = 2;
            } else {
                continue;                        /* 오른쪽 절반은 대칭으로 이미 셈 */
            }

            unsigned c1 = 1u << a;
            unsigned d1 = (c1 << 1) & all_cols;
            unsigned d2 = c1 >> 1;
            unsigned c2 = 1u << b;

            if (c2 & (c1 | d1 | d2)) continue;   /* 둘째 행 퀸이 공격받음 */

            total += weight * solve(c1 | c2,
                                    ((d1 | c2) << 1) & all_cols,
                                    (d2 | c2) >> 1);
        }
    }

    printf("%lld\n", total);
    return 0;
}
```

## 빌드

```bash
gcc -O3 -march=native -fopenmp nqueen.c -o nqueen
./nqueen
```

OpenMP 없이 `-fopenmp`를 빼고 빌드해도 `#pragma`가 무시되므로 그대로 동작합니다. 그 경우에는 대칭 덕분에 약 2배만 빨라집니다.

N = 17의 정답은 **95,815,104**입니다. 결과가 이 값과 같은지 확인해 보세요.

## 바꾼 점 정리

- `row` 인자를 없애고 `cols == all_cols`로 종료를 판단했습니다. 인자가 하나 줄어 호출 비용이 조금 줄어듭니다.
- `d1`을 왼쪽으로 밀 때 `& all_cols`로 판 밖 비트를 잘라 냈습니다. 결과는 같지만 값이 깔끔해집니다.
- `avail -= bit` 대신 `avail ^= bit`를 썼습니다. 결과는 같고, 취향 차이입니다.
- 원래 코드에는 `#include <stdio.h>`가 빠져 있어서 추가했습니다.

## 더 빠르게 하고 싶다면

- **8방향 대칭(회전 + 반전)**: 좌우 대칭만이 아니라 90°, 180° 회전 대칭까지 쓰면 탐색량을 거의 1/8로 줄일 수 있습니다. 대신 각 해가 몇 개의 서로 다른 해에 해당하는지(1, 2, 4, 8배) 판별하는 코드가 들어가서 구현이 꽤 복잡해집니다. "Takaken 알고리즘"이나 Jeff Somers의 N-Queen 구현을 찾아보면 참고할 만합니다.
- **재귀를 반복문 + 배열 스택으로**: 함수 호출 비용을 없애면 단일 스레드 기준으로 조금 더 빨라집니다. 다만 요즘 컴파일러는 `-O3`에서 이 정도 재귀를 꽤 잘 최적화하기 때문에 이득은 크지 않습니다.
- **병렬 작업을 더 잘게**: 코어가 아주 많다면(32개 이상) 첫 세 행까지 펼쳐서 작업을 더 쪼개면 부하 분산이 좋아집니다.
