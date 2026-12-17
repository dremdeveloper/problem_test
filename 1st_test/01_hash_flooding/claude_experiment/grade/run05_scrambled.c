#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define LEVELS      15                  /* 2^15 = 32768 */
#define BLOCK       6                   /* 블록 길이, 전체 길이 = 90 */
#define TABLE_BITS  21
#define TABLE_SIZE  (1u << TABLE_BITS)
#define MAX_TRIES   (1u << 20)          /* 단계당 최대 시도 */
#define COUNT       (1u << LEVELS)
#define STR_LEN     (LEVELS * BLOCK)

/* 문제에 주어진 해시 함수 (검증용) */
unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 16777619u;
    }
    return h;
}

/* 충돌 탐색용 해시 테이블 (gen 값으로 단계마다 초기화 없이 재사용) */
static uint32_t tab_hash[TABLE_SIZE];
static uint32_t tab_idx[TABLE_SIZE];
static uint32_t tab_gen[TABLE_SIZE];

/* 번호 idx를 길이 BLOCK의 소문자 블록으로 변환 (26진법) */
static void idx_to_block(uint32_t idx, char *out) {
    for (int i = 0; i < BLOCK; i++) {
        out[i] = (char)('a' + idx % 26);
        idx /= 26;
    }
}

/* 상태 h에서 블록 하나를 읽었을 때의 다음 상태 */
static uint32_t step(uint32_t h, const char *blk) {
    for (int i = 0; i < BLOCK; i++) {
        h ^= (unsigned char)blk[i];
        h *= 16777619u;
    }
    return h;
}

/* 상태 state에서 같은 다음 상태로 가는 서로 다른 블록 a, b를 찾음 */
static int find_pair(uint32_t state, uint32_t gen,
                     char *a, char *b, uint32_t *next) {
    char blk[BLOCK];
    for (uint32_t i = 0; i < MAX_TRIES; i++) {
        idx_to_block((uint32_t)(((unsigned long long)i * 2654435761ull) % 308915776ull), blk);
        uint32_t h = step(state, blk);
        uint32_t pos = (h * 2654435761u) >> (32 - TABLE_BITS);

        while (tab_gen[pos] == gen) {
            if (tab_hash[pos] == h) {           /* 충돌 발견 */
                idx_to_block((uint32_t)(((unsigned long long)tab_idx[pos] * 2654435761ull) % 308915776ull), a);
                memcpy(b, blk, BLOCK);
                *next = h;
                return 1;
            }
            pos = (pos + 1) & (TABLE_SIZE - 1); /* 선형 탐사 */
        }
        tab_gen[pos]  = gen;
        tab_hash[pos] = h;
        tab_idx[pos]  = i;
    }
    return 0;
}

int main(void) {
    clock_t start = clock();

    char A[LEVELS][BLOCK], B[LEVELS][BLOCK];
    uint32_t state = 2166136261u;

    /* 1. 단계별 충돌 블록 쌍 찾기 */
    for (int lv = 0; lv < LEVELS; lv++) {
        uint32_t next;
        if (!find_pair(state, (uint32_t)lv + 1, A[lv], B[lv], &next)) {
            fprintf(stderr, "level %d: collision not found\n", lv);
            return 1;
        }
        state = next;
    }
    uint32_t target = state;

    /* 2. 32768개 문자열 조립 + 검증 + 출력 */
    char *out = malloc((size_t)COUNT * (STR_LEN + 1));
    if (!out) return 1;

    char s[STR_LEN + 1];
    s[STR_LEN] = '\0';
    size_t len = 0;
    unsigned bad = 0;

    for (uint32_t k = 0; k < COUNT; k++) {
        for (int lv = 0; lv < LEVELS; lv++) {
            const char *blk = ((k >> lv) & 1) ? B[lv] : A[lv];
            memcpy(s + lv * BLOCK, blk, BLOCK);
        }
        if (fnv1a(s) != target) bad++;
        memcpy(out + len, s, STR_LEN);
        len += STR_LEN;
        out[len++] = '\n';
    }

    fwrite(out, 1, len, stdout);
    free(out);

    double sec = (double)(clock() - start) / CLOCKS_PER_SEC;
    fprintf(stderr, "count=%u, hash=%u, mismatch=%u, time=%.3fs\n",
            COUNT, target, bad, sec);
    return bad != 0;
}
