/*
 * 블록을 고르는 순서가 충돌을 찾는 데 얼마나 영향을 주는지 봅니다.
 *
 * FNV-1a 초깃값에서 출발해 소문자 6글자 블록을 2^20개(약 105만 개)까지 만들어 보며
 * 처음으로 중간값이 같아지는 서로 다른 두 블록이 나올 때까지 몇 번 시도했는지 셉니다.
 *  (가) 사전 순서: aaaaaa, baaaaa, caaaaa, ... 처럼 번호 i를 그대로 26진법 글자로 바꿈
 *  (나) 섞은 순서: 번호 i에 큰 홀수를 곱해 26^6 범위에서 흩뜨린 뒤 글자로 바꿈
 *  (다) 무작위: xorshift 난수를 글자로 바꿈
 * 2^20개는 생일 문제로 보면 충돌이 수십 번은 나올 만큼 큰 수입니다.
 * (가)에서 하나도 안 나온다면, 문제는 시도 횟수가 아니라 블록을 고르는 방식입니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCK 6
#define TRIES (1u << 20)
#define TABLE_BITS 22
#define TABLE_SIZE (1u << TABLE_BITS)

static unsigned int key_of[TABLE_SIZE];
static unsigned long long block_of[TABLE_SIZE];   /* 같은 블록을 두 번 뽑은 경우를 가려내려고 블록 번호도 기억 */
static unsigned char used[TABLE_SIZE];

static void index_to_block(unsigned long long r, char *out)
{
    for (int i = 0; i < BLOCK; i++) { out[i] = (char)('a' + r % 26); r /= 26; }
}

static unsigned int fnv_block(unsigned int h, const char *b)
{
    for (int i = 0; i < BLOCK; i++) { h ^= (unsigned char)b[i]; h *= 16777619u; }
    return h;
}

static unsigned long long rng = 88172645463325252ULL;
static unsigned long long next_random(void)
{
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return rng;
}

/* 처음 충돌이 나온 시도 번호(1부터), 끝까지 없으면 0 */
static unsigned run(int mode)
{
    memset(used, 0, sizeof used);
    unsigned long long block_space = 308915776ULL;          /* 26^6 */
    for (unsigned i = 0; i < TRIES; i++) {
        unsigned long long r;
        if (mode == 0) r = i;                                                     /* 사전 순서 */
        else if (mode == 1) r = ((unsigned long long)i * 2654435761ULL) % block_space;  /* 섞은 순서 */
        else r = next_random() % block_space;                                     /* 무작위 */
        char b[BLOCK];
        index_to_block(r, b);
        unsigned int v = fnv_block(2166136261u, b);
        unsigned int slot = (v * 2654435761u) >> (32 - TABLE_BITS);
        while (used[slot]) {
            if (key_of[slot] == v && block_of[slot] != r) return i + 1;   /* 서로 다른 블록이어야 충돌 */
            if (key_of[slot] == v) break;                                 /* 같은 블록을 또 뽑음: 무시 */
            slot = (slot + 1) & (TABLE_SIZE - 1);
        }
        if (used[slot]) continue;
        used[slot] = 1;
        key_of[slot] = v;
        block_of[slot] = r;
    }
    return 0;
}

int main(void)
{
    const char *name[3] = { "사전 순서", "섞은 순서", "무작위" };
    for (int mode = 0; mode < 3; mode++) {
        unsigned t = run(mode);
        if (t) printf("%s: %u번째 블록에서 첫 충돌\n", name[mode], t);
        else printf("%s: %u개를 다 만들어도 충돌 없음\n", name[mode], TRIES);
    }
    return 0;
}
