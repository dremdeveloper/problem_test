지금 코드는 이미 비트마스크 백트래킹이라 알고리즘 뼈대는 좋습니다. 여기서 더 빠르게 만들 수 있는 방법은 크게 세 가지입니다.

1. **좌우 대칭 이용해서 탐색량 절반으로 줄이기**
   어떤 해를 좌우로 뒤집어도 여전히 해입니다. 그래서 첫 행의 퀸을 왼쪽 절반 열에만 두고 센 다음 2배 하면 됩니다.
   N이 홀수면 첫 행 가운데 열이 남는데, 이 경우는 두 번째 행의 퀸을 왼쪽 절반에만 두고 세서 2배 하면 됩니다. 첫 행이 가운데이면 좌우 반전해도 첫 행은 그대로이고 두 번째 행만 좌우가 바뀌기 때문입니다. (두 번째 행은 가운데 열에 올 수 없으니 왼쪽/오른쪽 둘 중 하나입니다.)

2. **멀티코어로 병렬 처리하기**
   첫 두 행의 배치를 미리 펼쳐서 작업 목록을 만들고, 각 작업을 OpenMP로 여러 스레드에 나눠 돌립니다. 작업마다 걸리는 시간이 들쭉날쭉하므로 `schedule(dynamic)`을 씁니다. 코어 수에 거의 비례해서 빨라집니다.

3. **재귀 함수 자체를 조금 가볍게**
   - `row == n` 비교 대신 `cols == all`(모든 열이 찼음)로 종료를 판단해서 인자 하나(row)를 없앱니다.
   - `all`을 전역 대신 인자로 넘기면 컴파일러가 레지스터에 두기 쉽습니다.
   - `-O3 -march=native`로 컴파일합니다. (원본 코드는 `#include <stdio.h>`도 빠져 있습니다.)

## 개선된 코드

```c
#include <stdio.h>
#include <stdint.h>

/* 남은 행들을 채우는 경우의 수 */
static uint64_t solve(uint32_t cols, uint32_t d1, uint32_t d2, uint32_t all)
{
    if (cols == all) return 1;          /* 모든 열에 퀸이 놓임 = 모든 행 완료 */

    uint64_t total = 0;
    uint32_t avail = ~(cols | d1 | d2) & all;
    while (avail) {
        uint32_t bit = avail & (0u - avail);   /* 가장 낮은 1비트 */
        avail ^= bit;
        total += solve(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, all);
    }
    return total;
}

typedef struct {
    uint32_t cols, d1, d2;   /* 두 번째 행까지 놓은 뒤의 상태 */
    int weight;              /* 대칭으로 몇 배 할지 */
} Task;

int main(void)
{
    const int n = 17;                     /* 2 <= n <= 31 */
    const uint32_t all = (1u << n) - 1;
    const int half = n / 2;

    static Task tasks[32 * 32];
    int nt = 0;

    /* 첫 두 행 배치를 작업 목록으로 펼치기 (대칭 적용) */
    for (int c0 = 0; c0 < n; c0++) {
        int is_middle = (n % 2 == 1) && (c0 == half);
        if (c0 >= half && !is_middle) continue;   /* 오른쪽 절반은 대칭으로 대체 */

        uint32_t b0 = 1u << c0;
        uint32_t cols = b0, d1 = b0 << 1, d2 = b0 >> 1;
        uint32_t avail = ~(cols | d1 | d2) & all;

        /* 첫 행이 가운데 열이면 두 번째 행은 왼쪽 절반만 */
        if (is_middle) avail &= (1u << half) - 1;

        while (avail) {
            uint32_t bit = avail & (0u - avail);
            avail ^= bit;
            tasks[nt].cols   = cols | bit;
            tasks[nt].d1     = (d1 | bit) << 1;
            tasks[nt].d2     = (d2 | bit) >> 1;
            tasks[nt].weight = 2;
            nt++;
        }
    }

    long long total = 0;

    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int i = 0; i < nt; i++) {
        total += (long long)tasks[i].weight *
                 (long long)solve(tasks[i].cols, tasks[i].d1, tasks[i].d2, all);
    }

    printf("%lld\n", total);   /* N = 17 이면 95815104 */
    return 0;
}
```

컴파일은 이렇게 합니다.

```bash
gcc -O3 -march=native -fopenmp nqueen.c -o nqueen
./nqueen
```

`-fopenmp` 없이 컴파일하면 `#pragma`가 무시되고 단일 스레드로 돌아가는데, 그래도 대칭 덕분에 원본보다 약 2배 빠릅니다.

## 얼마나 빨라지나

- 대칭: 약 2배
- 병렬화: 코어 수만큼 (8코어면 대략 6~8배)
- 합치면 8코어 기준으로 원본 대비 대략 10배 이상을 기대할 수 있습니다. 정확한 수치는 CPU에 따라 다르니 직접 `time ./nqueen`으로 재 보세요.

## 더 욕심낸다면

- **재귀를 반복문 + 명시적 스택으로 바꾸기**: 함수 호출 비용을 없애면 단일 스레드 기준으로 10~30% 정도 더 빨라지는 경우가 많습니다.
- **마지막 한두 행 특수 처리**: 마지막 행에서는 `avail`이 0이 아니면 해가 1개이므로 재귀를 한 번 덜 들어갈 수 있습니다.
- **회전 대칭까지 이용 (Somers 알고리즘 등)**: 좌우 반전뿐 아니라 90도/180도 회전 대칭까지 쓰면 이론상 약 8배까지 줄일 수 있지만, 코드가 훨씬 복잡해집니다. N = 17 정도라면 위 코드(좌우 대칭 + 병렬화)로 충분합니다.
