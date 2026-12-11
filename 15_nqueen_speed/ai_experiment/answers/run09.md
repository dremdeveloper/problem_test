이미 비트마스크 백트래킹을 쓰고 있어서 알고리즘 뼈대는 꽤 빠른 편입니다. 여기서 더 빠르게 하려면 보통 아래 순서로 손을 봅니다.

1. **좌우 대칭 이용 (약 2배)**: 첫 행의 퀸을 왼쪽 절반에만 놓고 센 뒤 2를 곱합니다. 해를 좌우로 뒤집으면 또 다른 해가 되기 때문입니다. N이 홀수면 가운데 열은 따로 처리해야 합니다.
2. **재귀 오버헤드 줄이기**: `row` 인자 대신 `cols == all_cols`(모든 열이 찼는지)로 종료를 판단하면 인자가 하나 줄어듭니다.
3. **멀티코어 병렬화 (코어 수만큼)**: 첫 두 행의 배치를 작업 단위로 쪼개 OpenMP로 나눠 돌립니다.
4. **컴파일 옵션**: `-O2` 이상은 꼭 켜세요. 최적화 없이 컴파일하면 몇 배 느립니다.

참고로 원래 코드에는 `#include <stdio.h>`가 빠져 있습니다.

## 1단계: 대칭만 적용한 버전 (단일 스레드)

```c
#include <stdio.h>

static unsigned all_cols;   /* 아래 n비트가 1 */

/* cols: 사용한 열, d1/d2: 다음 행 기준 대각선 공격 위치 */
static long long solve(unsigned cols, unsigned d1, unsigned d2)
{
    if (cols == all_cols) return 1;          /* n개를 다 놓음 */

    long long total = 0;
    unsigned avail = ~(cols | d1 | d2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;       /* 가장 낮은 1비트 */
        avail ^= bit;
        total += solve(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

long long count_queens(int n)
{
    if (n == 1) return 1;

    all_cols = (1u << n) - 1;
    int half = n / 2;
    long long total = 0;

    /* 첫 행: 왼쪽 절반(열 0 ~ half-1)에만 놓고 2배 */
    for (int c = 0; c < half; c++) {
        unsigned bit = 1u << c;
        total += solve(bit, bit << 1, bit >> 1);
    }
    total *= 2;

    /* n이 홀수: 첫 행 가운데 열.
       둘째 행 퀸은 가운데에 올 수 없으므로 왼쪽 절반만 세고 2배 */
    if (n & 1) {
        unsigned mid = 1u << half;
        unsigned cols = mid, d1 = mid << 1, d2 = mid >> 1;
        unsigned avail = ~(cols | d1 | d2) & ((1u << half) - 1);
        long long sub = 0;
        while (avail) {
            unsigned bit = avail & -avail;
            avail ^= bit;
            sub += solve(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
        total += sub * 2;
    }
    return total;
}

int main(void)
{
    printf("%lld\n", count_queens(17));   /* 95815104 */
    return 0;
}
```

컴파일은 이렇게 하세요.

```bash
gcc -O3 -march=native nqueen.c -o nqueen
```

원래 코드 대비 대략 2배 빨라집니다.

## 2단계: OpenMP로 병렬화

대칭으로 줄인 뒤에도 첫 행 기준으로는 작업이 8~9개뿐이라 코어에 고르게 나누기 어렵습니다. 그래서 첫 두 행의 배치를 미리 펼쳐서 작업 목록을 만들고, 그걸 동적 스케줄링으로 나눕니다. 대칭 때문에 붙는 배수(2배)는 작업마다 `weight`로 들고 다닙니다.

```c
#include <stdio.h>

static unsigned all_cols;

typedef struct {
    unsigned cols, d1, d2;
    int weight;              /* 대칭 배수 */
} Task;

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

/* 첫 행에 bit0을 놓은 상태에서, 둘째 행 후보(mask 안)를 전부 작업으로 추가 */
static int add_tasks(Task *tasks, int cnt, unsigned bit0, unsigned mask, int weight)
{
    unsigned cols = bit0, d1 = bit0 << 1, d2 = bit0 >> 1;
    unsigned avail = ~(cols | d1 | d2) & mask;
    while (avail) {
        unsigned bit = avail & -avail;
        avail ^= bit;
        tasks[cnt].cols = cols | bit;
        tasks[cnt].d1 = (d1 | bit) << 1;
        tasks[cnt].d2 = (d2 | bit) >> 1;
        tasks[cnt].weight = weight;
        cnt++;
    }
    return cnt;
}

long long count_queens(int n)
{
    if (n == 1) return 1;
    if (n < 4) return 0;    /* n = 2, 3은 해가 없음 */

    all_cols = (1u << n) - 1;
    int half = n / 2;

    static Task tasks[32 * 32];
    int cnt = 0;

    /* 첫 행 왼쪽 절반: 둘째 행은 전체 열 후보, 배수 2 */
    for (int c = 0; c < half; c++)
        cnt = add_tasks(tasks, cnt, 1u << c, all_cols, 2);

    /* n 홀수, 첫 행 가운데: 둘째 행은 왼쪽 절반만, 배수 2 */
    if (n & 1)
        cnt = add_tasks(tasks, cnt, 1u << half, (1u << half) - 1, 2);

    long long total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int i = 0; i < cnt; i++)
        total += tasks[i].weight * solve(tasks[i].cols, tasks[i].d1, tasks[i].d2);

    return total;
}

int main(void)
{
    printf("%lld\n", count_queens(17));   /* 95815104 */
    return 0;
}
```

```bash
gcc -O3 -march=native -fopenmp nqueen_omp.c -o nqueen_omp
```

N = 17이면 작업이 100개 남짓 생겨서 8코어 정도까지는 꽤 고르게 나뉩니다. 대칭으로 얻은 2배에 코어 수만큼이 더해지니, 8코어 기준으로 원래 코드보다 10배 이상 빨라지는 걸 기대할 수 있습니다. 코어가 더 많다면 셋째 행까지 펼쳐서 작업을 더 잘게 쪼개면 됩니다.

## 더 줄이고 싶다면

- **회전 대칭까지 이용**: 좌우 대칭만이 아니라 90도·180도 회전까지 쓰면 이론상 최대 8배까지 줄일 수 있습니다. 다만 "회전해도 같은 해"를 따로 세야 해서 코드가 꽤 복잡해집니다. 해 개수만 필요하다면 위의 좌우 대칭 + 병렬화가 노력 대비 효과가 가장 좋습니다.
- **마지막 행 미리 처리**: 남은 행이 하나일 때는 재귀를 한 번 더 들어가지 말고 `avail`이 0인지 아닌지만 보면 함수 호출이 한 단계 줄어듭니다. 체감은 10~20% 정도입니다.

정답 확인용으로, N = 17의 해 개수는 **95,815,104**개입니다.
