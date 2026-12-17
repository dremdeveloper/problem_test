/* 문제 01 추가 실험: 소문자 3~5글자 문자열을 전부 해시해 서로 다른 해시값이 몇 개인지 셉니다(생일 문제의 가정 확인). */
#include <stdio.h>
#include <stdlib.h>
typedef unsigned u;

static int c(const void *a, const void *b) {
    u x = *(u *)a, y = *(u *)b;
    return (x > y) - (x < y);
}

int main() {
    for (int L = 3; L <= 5; L++) {
        long n = 1;
        for (int i = 0; i < L; i++)
            n *= 26;
        u *a = malloc(n * 4);
        for (long i = 0; i < n; i++) {
            long t = i;
            u h = 2166136261u;
            for (int k = 0; k < L; k++) {
                h ^= 'a' + t % 26;
                h *= 16777619u;
                t /= 26;
            }
            a[i] = h;
        }
        qsort(a, n, 4, c);
        long d = 1;
        for (long i = 1; i < n; i++)
            d += a[i] != a[i - 1];
        printf("길이 %d 전체 %ld개, 서로 다른 해시값 %ld개, 고르게 퍼진다면 기대되는 충돌 쌍 %.1f\n", L, n, d,
               (double)n * n / 2 / 4294967296.0);
    }
    return 0;
}
