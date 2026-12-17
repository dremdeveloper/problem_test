/* 문제 07 2차 풀이. 실행: ./josephus < in07.txt   /  ./josephus --stress
 * 일부러 넣는 오류: -DNOK1(K=1을 따로 처리하지 않음) -DNOMOD(n < K에서 한 명씩 줄이기 생략) -DINT32 -DZERO(1을 더하지 않음) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef INT32
typedef int num;
#else
typedef long long num;
#endif
static long long steps;

static num J(num n, num k) {
    /* 큰 n에서 작은 n으로 내려가며 크기를 적어 두고, 올라오며 번호를 되돌림 */
    static num h[200000];
    int d = 0;
    while (n >= k && n > 1) {
        h[d++] = n;
        n -= n / k;
        steps++;
    }
    num x = 0;
    for (num m = 2; m <= n; m++) {
        x = (x + k) % m;
        steps++;
    }
    while (d) {
        n = h[--d];
        x -= n % k;
        if (x < 0)
            x += n;
        else
            x += x / (k - 1);
    }
    return x;
}

static long long solve(long long n, long long k) {
#ifndef NOK1
    if (k == 1)
        return n;
#endif
#ifdef ZERO
    return J((num)n, (num)k);
#else
    return J((num)n, (num)k) + 1;
#endif
}

static long long list(int n, int k) {
    int *nx = malloc(sizeof(int) * (size_t)n);
    for (int i = 0; i < n; i++)
        nx[i] = (i + 1) % n;
    int p = n - 1;
    for (int left = n; left > 1; left--) {
        for (int i = 1; i < k; i++)
            p = nx[p];
        nx[p] = nx[nx[p]];
    }
    int r = p + 1;
    free(nx);
    return r;
}

static long long on(long long n, long long k) {
    long long x = 0;
    for (long long m = 2; m <= n; m++)
        x = (x + k) % m;
    return x + 1;
}

int main(int c, char **v) {
    if (c > 1 && !strcmp(v[1], "--stress")) {
        int bad = 0, T = 0;
        for (int n = 1; n <= 150; n++)
            for (int k = 1; k <= 200; k++) {
                T++;
                long long a = solve(n, k);
                if (a != list(n, k) || a != on(n, k))
                    bad++;
            }
        printf("N 1~150, K 1~200 %d쌍: 원형 리스트·O(N) 점화식과 불일치 %d\n", T, bad);
        steps = 0;
        long long a = solve(1000000000000000000LL, 3);
        printf("N=10^18 K=3 -> %lld, 반복 %lld번\n", a, steps);
        steps = 0;
        a = solve(1000000000000000000LL, 1000);
        printf("N=10^18 K=1000 -> %lld, 반복 %lld번\n", a, steps);
        printf("N=10 K=3 -> %lld, K=1 -> %lld\nK=2, N=1~32:", solve(10, 3), solve(10, 1));
        for (int n = 1; n <= 32; n++)
            printf(" %lld", solve(n, 2));
        puts("");
        return bad != 0;
    }
    long long n, k;
    while (scanf("%lld %lld", &n, &k) == 2)
        printf("%lld\n", solve(n, k));
}
