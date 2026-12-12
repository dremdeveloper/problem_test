/*
 * 문제 12 설명 확인 실험: 100의 배수 키에서 탐사 횟수를 정하는 것이 정말 "100과 m의 최대공약수"인지 봅니다.
 *
 * 키 100, 200, 300, ...을 적재율 0.9까지 넣고 해시 key % m으로 선형 탐사합니다(probe_keys.c와 같은 규칙).
 * m을 100,000 근처에서 최대공약수 g = gcd(100, m)가 1, 2, 4, 5, 10, 20, 25, 50, 100이 되도록 골라
 * 성공 탐색과 실패 탐색의 평균 탐사 횟수를 잽니다.
 * 키 100k를 m으로 나눈 나머지는 g의 배수뿐이라 처음 닿는 칸이 m/g개로 줄어듭니다.
 * 설명이 맞다면 g가 클수록 탐사 횟수가 늘어야 합니다.
 * 오른쪽 두 열은 키의 비트를 한 번 섞은 뒤 나머지를 구한 경우로, 섞기만 해도 g와 상관없어지는지 봅니다.
 */
#include <stdio.h>
#include <stdlib.h>

static unsigned long long st;
static unsigned rnd(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return (unsigned)(st >> 32); }

static char *used;
static unsigned *keyat;

/* 키의 비트를 골고루 섞는 함수(MurmurHash3의 마무리 단계 fmix32) */
static unsigned mix(unsigned h)
{
    h ^= h >> 16; h *= 0x85ebca6bu;
    h ^= h >> 13; h *= 0xc2b2ae35u;
    h ^= h >> 16;
    return h;
}

static void run(int m, int mixed, double *succ, double *fail)
{
    for (int i = 0; i < m; i++) used[i] = 0;
    int n = (int)(0.9 * m);
    long long p = 0;
    for (int k = 0; k < n; k++) {
        unsigned key = (unsigned)(k + 1) * 100u;
        int h = (int)((mixed ? mix(key) : key) % (unsigned)m), c = 1;
        while (used[h]) { h = h + 1 == m ? 0 : h + 1; c++; }
        used[h] = 1; keyat[h] = key; p += c;
    }
    *succ = (double)p / n;
    st = 0x9E3779B97F4A7C15ULL;
    long long q = 0; int T = 1000000, done = 0;
    while (done < T) {
        unsigned key = rnd();
        int h = (int)((mixed ? mix(key) : key) % (unsigned)m), c = 1, found = 0;
        while (used[h]) { if (keyat[h] == key) { found = 1; break; } h = h + 1 == m ? 0 : h + 1; c++; }
        if (found) continue;
        q += c; done++;
    }
    *fail = (double)q / T;
}

static int gcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }

int main(void)
{
    used = malloc(200000); keyat = malloc(200000 * sizeof *keyat);
    int ms[9] = { 100003, 100002, 100004, 100005, 100010, 100020, 100025, 100050, 100000 };
    printf("키 100, 200, 300, ..., 적재율 0.9 (식: 성공 5.50, 실패 50.50)\n");
    printf("%7s %4s %12s %12s | %16s %16s\n", "m", "g", "성공", "실패", "섞은 뒤 성공", "섞은 뒤 실패");
    for (int i = 0; i < 9; i++) {
        double s, f, s2, f2;
        run(ms[i], 0, &s, &f);
        run(ms[i], 1, &s2, &f2);
        printf("%7d %4d %12.2f %12.2f | %16.2f %16.2f\n", ms[i], gcd(100, ms[i]), s, f, s2, f2);
    }
    return 0;
}
