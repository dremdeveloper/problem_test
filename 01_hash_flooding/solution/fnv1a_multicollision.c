/*
 * 문제 01 본 문제: FNV-1a 해시값이 모두 같은 문자열 32,768개 만들기
 *
 * 방법(Joux의 다중 충돌)
 *  1. 현재 해시 중간값 h에서 출발해, 영어 소문자 6글자 블록을 무작위로 만들며
 *     h를 이어 계산한 값을 해시 테이블에 기록합니다. 같은 값이 나온 서로 다른
 *     두 블록을 찾으면 충돌 쌍 하나입니다(생일 문제: 약 2^16번 시도).
 *  2. 두 블록 중 어느 쪽을 붙여도 중간값이 같으므로, 그 값에서 출발해 다음 쌍을 찾습니다.
 *  3. 15쌍을 찾으면 단계마다 둘 중 하나를 고르는 2^15 = 32,768가지 90자 문자열이
 *     모두 같은 해시값을 가집니다.
 *
 * 조건 확인: 서로 다름, 영어 소문자, 100자 이하, 전체 1초 이내
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FNV_PRIME 16777619u
#define FNV_INIT  2166136261u
#define BLOCK 6
#define PAIRS 15
#define TABLE_BITS 20
#define TABLE_SIZE (1u << TABLE_BITS)

/* 원고 A_1_2와 같은 함수 */
unsigned int fnv1a(const char* s) {
    unsigned int h = FNV_INIT;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= FNV_PRIME;
    }
    return h;
}

/* 중간값 h에서 n글자를 이어 계산 */
unsigned int fnv_continue(unsigned int h, const char* s, int n) {
    for (int i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= FNV_PRIME;
    }
    return h;
}

static unsigned long long rng_state = 88172645463325252ULL;
static unsigned long long next_random(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

/* 난수 하나를 소문자 6글자로 바꿉니다. 같은 난수는 같은 블록이 됩니다. */
static void random_to_block(unsigned long long r, char* out) {
    for (int i = 0; i < BLOCK; i++) {
        out[i] = 'a' + (char)(r % 26);
        r /= 26;
    }
    out[BLOCK] = '\0';
}

/* 생일 문제 탐색용 해시 테이블: 중간값 -> 그 값을 만든 난수 */
static unsigned int table_key[TABLE_SIZE];
static unsigned long long table_val[TABLE_SIZE];
static unsigned char table_used[TABLE_SIZE];

static char blocks[PAIRS][2][BLOCK + 1];

int main(int argc, char** argv) {
    /* --print를 주면 문자열 32,768개를 표준 출력에, 확인 결과는 표준 오류에 씁니다. */
    int print = argc > 1 && strcmp(argv[1], "--print") == 0;
    FILE* info = print ? stderr : stdout;
    clock_t start = clock();
    unsigned int h = FNV_INIT;
    long long tries = 0;

    for (int step = 0; step < PAIRS; step++) {
        memset(table_used, 0, sizeof table_used);
        for (;;) {
            unsigned long long r = next_random();
            char b[BLOCK + 1];
            random_to_block(r, b);
            tries++;
            unsigned int v = fnv_continue(h, b, BLOCK);
            unsigned int idx = (v * 2654435761u) >> (32 - TABLE_BITS);
            int done = 0;
            while (table_used[idx]) {
                if (table_key[idx] == v) {
                    char c[BLOCK + 1];
                    random_to_block(table_val[idx], c);
                    if (strcmp(b, c) != 0) {          /* 서로 다른 블록이면 충돌 쌍 */
                        strcpy(blocks[step][0], c);
                        strcpy(blocks[step][1], b);
                        done = 1;
                    }
                    break;
                }
                idx = (idx + 1) & (TABLE_SIZE - 1);
            }
            if (done) break;
            if (!table_used[idx]) {
                table_used[idx] = 1;
                table_key[idx] = v;
                table_val[idx] = r;
            }
        }
        h = fnv_continue(h, blocks[step][0], BLOCK);
    }
    double pair_time = (double)(clock() - start) / CLOCKS_PER_SEC;

    /* 32,768개를 만들고 조건을 하나씩 확인 */
    static char all[32768][PAIRS * BLOCK + 1];
    for (int m = 0; m < 32768; m++) {
        for (int i = 0; i < PAIRS; i++) {
            memcpy(all[m] + BLOCK * i, blocks[i][(m >> i) & 1], BLOCK);
        }
        all[m][PAIRS * BLOCK] = '\0';
    }
    double total_time = (double)(clock() - start) / CLOCKS_PER_SEC;

    unsigned int target = fnv1a(all[0]);
    int same = 1, lower = 1, distinct = 1;
    for (int m = 0; m < 32768; m++) {
        if (fnv1a(all[m]) != target) same = 0;
        for (int i = 0; all[m][i]; i++) {
            if (all[m][i] < 'a' || all[m][i] > 'z') lower = 0;
        }
    }
    /* 블록 쌍이 서로 다르므로 고른 비트가 다르면 문자열도 다르지만, 직접 확인합니다. */
    qsort(all, 32768, sizeof all[0], (int (*)(const void*, const void*))strcmp);
    for (int m = 1; m < 32768; m++) {
        if (strcmp(all[m - 1], all[m]) == 0) distinct = 0;
    }

    fprintf(info, "충돌 쌍 15개를 찾는 데 시도 %lld번, %.3f초\n", tries, pair_time);
    fprintf(info, "문자열 32768개 생성까지 %.3f초\n", total_time);
    fprintf(info, "해시값 모두 같음: %s (값 %u)\n", same ? "예" : "아니요", target);
    fprintf(info, "모두 서로 다름: %s, 모두 소문자: %s, 길이: %d자\n",
           distinct ? "예" : "아니요", lower ? "예" : "아니요", PAIRS * BLOCK);
    fprintf(info, "FNV-1a(\"Aa\") = %u, FNV-1a(\"BB\") = %u (몸풀기 요령이 통하지 않음)\n",
           fnv1a("Aa"), fnv1a("BB"));
    if (print) {
        for (int m = 0; m < 32768; m++) puts(all[m]);
    }
    return 0;
}
