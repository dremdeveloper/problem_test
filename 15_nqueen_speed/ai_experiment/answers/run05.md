비트마스크로 백트래킹하는 지금 방식도 이미 꽤 좋은 출발점입니다. 여기서 실제로 체감되는 속도 향상은 대체로 다음 네 가지에서 나옵니다.

1. **컴파일 최적화 옵션 켜기**: `-O0`(기본값)으로 빌드했다면 `-O2` 또는 `-O3 -march=native`만 붙여도 몇 배 빨라집니다. 가장 먼저 확인할 부분입니다.
2. **좌우 대칭 이용하기 (약 2배)**: 첫 행의 퀸을 왼쪽 절반에만 놓고 센 뒤 2를 곱합니다. 해를 좌우로 뒤집으면 또 다른 해가 되므로 개수가 정확히 같습니다. N이 홀수라 첫 행 퀸이 정가운데 열에 놓이는 경우는, 둘째 행 퀸을 왼쪽 절반에만 놓고 2를 곱하면 됩니다.
3. **마지막 행은 비트 개수로 한 번에 세기**: 마지막 행에서는 놓을 수 있는 칸 하나하나가 곧 해이므로, 한 칸씩 내려가 보지 않고 `popcount(avail)`로 바로 더합니다.
4. **멀티스레드로 나눠 돌리기 (코어 수만큼)**: 첫 행에 퀸을 어디 놓느냐에 따라 나뉘는 하위 문제들은 서로 독립적입니다. OpenMP로 이 갈래들을 여러 코어에 나눠 맡깁니다.

덧붙여 재귀를 명시적 스택을 쓰는 반복문으로 바꾸면 함수 호출 비용이 줄어 조금 더 빨라집니다. 아래 코드는 이것까지 모두 반영한 버전입니다. (원래 코드에는 `#include <stdio.h>`도 빠져 있어 함께 넣었습니다.)

```c
#include <stdio.h>

static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

/* start_row 행부터 끝까지 채우는 경우의 수를 반복문(명시적 스택)으로 센다 */
static long long count_iter(int start_row, unsigned cols, unsigned diag1, unsigned diag2)
{
    int remaining = n - start_row;          /* 남은 행 수 */
    if (remaining == 0) return 1;

    unsigned st_avail[32], st_cols[32], st_d1[32], st_d2[32];
    long long total = 0;
    int depth = 0;

    st_cols[0] = cols;
    st_d1[0]   = diag1;
    st_d2[0]   = diag2;
    st_avail[0] = ~(cols | diag1 | diag2) & all_cols;

    while (depth >= 0) {
        /* 마지막 행: 놓을 수 있는 칸 수가 곧 해의 수 */
        if (depth == remaining - 1) {
            total += __builtin_popcount(st_avail[depth]);
            depth--;
            continue;
        }

        unsigned avail = st_avail[depth];
        if (avail == 0) {          /* 이 행에 더 놓을 곳이 없으면 한 행 위로 */
            depth--;
            continue;
        }

        unsigned bit = avail & -avail;      /* 가장 낮은 비트 하나 고르기 */
        st_avail[depth] = avail ^ bit;

        unsigned nc  = st_cols[depth] | bit;
        unsigned nd1 = (st_d1[depth] | bit) << 1;
        unsigned nd2 = (st_d2[depth] | bit) >> 1;

        depth++;
        st_cols[depth]  = nc;
        st_d1[depth]    = nd1;
        st_d2[depth]    = nd2;
        st_avail[depth] = ~(nc | nd1 | nd2) & all_cols;
    }
    return total;
}

int main(void)
{
    n = 17;
    all_cols = (1u << n) - 1;

    if (n == 1) {               /* 대칭 처리로는 n=1이 0이 되므로 따로 처리 */
        printf("1\n");
        return 0;
    }

    int half = n / 2;
    long long total = 0;

    /* 1) 첫 행 퀸을 왼쪽 절반(0 ~ half-1열)에 놓는 경우: 세고 2배 */
    #pragma omp parallel for reduction(+:total) schedule(dynamic, 1)
    for (int c = 0; c < half; c++) {
        unsigned bit = 1u << c;
        total += 2 * count_iter(1, bit, bit << 1, bit >> 1);
    }

    /* 2) n이 홀수이고 첫 행 퀸이 정가운데 열인 경우:
          둘째 행 퀸을 왼쪽 절반에만 놓고 세서 2배 */
    if (n & 1) {
        unsigned bit = 1u << half;
        unsigned cols = bit, d1 = bit << 1, d2 = bit >> 1;
        unsigned avail = ~(cols | d1 | d2) & all_cols & (bit - 1);

        unsigned cand[32];
        int k = 0;
        while (avail) {
            unsigned b = avail & -avail;
            avail ^= b;
            cand[k++] = b;
        }

        #pragma omp parallel for reduction(+:total) schedule(dynamic, 1)
        for (int i = 0; i < k; i++) {
            unsigned b = cand[i];
            total += 2 * count_iter(2, cols | b, (d1 | b) << 1, (d2 | b) >> 1);
        }
    }

    printf("%lld\n", total);   /* N=17이면 95815104 */
    return 0;
}
```

**컴파일과 실행**

```bash
gcc -O3 -march=native -fopenmp nqueen.c -o nqueen
./nqueen
```

`-fopenmp`를 빼고 컴파일해도 `#pragma omp` 줄이 무시될 뿐 단일 스레드로 똑같이 동작합니다. MSVC를 쓴다면 `__builtin_popcount` 대신 `__popcnt`를 쓰고 `/openmp /O2` 옵션을 주면 됩니다.

**얼마나 빨라지나**

- 대칭으로 약 2배, 마지막 행 popcount와 반복문 전환으로 몇십 퍼센트가 더 빨라집니다.
- 여기에 코어 수만큼 곱해집니다. 다만 첫 행 기준으로는 갈래가 8~9개뿐이고 갈래마다 일의 양이 달라서, 코어가 많은 기계에서는 몇몇 스레드가 일찍 놀게 됩니다. 이럴 때는 첫 두 행(또는 세 행)까지 미리 놓아 본 조합들을 작업 목록으로 만들어 나누면 부하가 고르게 퍼집니다.
- 결과적으로 원래 코드를 `-O0`로 돌리던 것과 비교하면 수십 배 차이를 기대할 수 있습니다. 정확한 시간은 CPU와 코어 수에 따라 달라집니다.

**더 나가고 싶다면**

- 좌우 대칭뿐 아니라 회전과 상하 대칭까지 쓰는 방법(정사각형의 8가지 대칭을 모두 이용해 "서로 다른 해"를 세고 대칭 개수로 곱하는 방식)도 있습니다. 구현은 꽤 까다로워지지만 이론상 추가로 몇 배 더 줄일 수 있습니다.
- N이 더 커지면(20 이상) GPU로 하위 문제를 나눠 돌리는 방식도 많이 씁니다.
