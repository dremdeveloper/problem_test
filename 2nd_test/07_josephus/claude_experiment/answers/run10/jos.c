/* 요세푸스 문제: 한 바퀴에 제외되는 사람을 한꺼번에 처리한다.
 * 입력: 'N K' 줄을 파일 끝까지 (1 <= N <= 10^18, 1 <= K <= 1000)
 * 출력: 줄마다 생존자의 원래 번호(1부터 셈) */
#include <stdio.h>
#include <stdlib.h>

static long long *st = NULL; /* 바퀴를 시작할 때의 인원 */
static size_t cap = 0;

static void put(size_t i, long long v)
{
    if (i >= cap) {
        size_t ncap = cap ? cap * 2 : 1024;
        long long *p = realloc(st, ncap * sizeof *p);
        if (p == NULL) {
            fprintf(stderr, "메모리 부족\n");
            exit(1);
        }
        st = p;
        cap = ncap;
    }
    st[i] = v;
}

static long long josephus(long long n, long long k)
{
    if (k == 1)
        return n; /* 차례로 제외되므로 마지막 사람이 남는다 */

    /* 내려가기: 인원이 k 이상이면 한 바퀴에 m / k명을 제외한다 */
    size_t top = 0;
    long long m = n;
    while (m >= k) {
        put(top++, m);
        m -= m / k;
    }

    /* 인원이 k보다 적은 구간: 한 명씩 늘리는 점화식 (내부 번호는 0부터) */
    long long r = 0;
    for (long long i = 2; i <= m; i++)
        r = (r + k) % i;

    /* 올라가기: 다시 매긴 번호를 바퀴 시작 때의 번호로 되돌린다 */
    while (top > 0) {
        long long c = st[--top];
        r -= c % k;
        if (r < 0)
            r += c;           /* 마지막 제외자 뒤에 남아 있던 사람 */
        else
            r += r / (k - 1); /* 앞에서 제외된 사람 수만큼 밀어 준다 */
    }
    return r + 1; /* 출력할 때 한 번만 1을 더한다 */
}

int main(void)
{
    long long n, k;
    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", josephus(n, k));
    free(st);
    return 0;
}
