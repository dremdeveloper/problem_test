## 아이디어

FNV-1a는 문자를 하나씩 읽으면서 내부 상태 `h`를 갱신하고, 마지막 상태를 그대로 해시값으로 내놓습니다. 그래서 다음 성질이 성립합니다.

> 두 문자열 X, Y를 읽은 뒤의 내부 상태가 같다면, 뒤에 같은 문자열 Z를 붙여도 X+Z와 Y+Z의 해시는 같습니다.

이 성질을 이용해 "충돌 블록 쌍"을 사슬처럼 이어 붙입니다.

1. 초기 상태 S0 = 2166136261에서 시작해, 길이 6인 서로 다른 소문자 블록 a1, b1 중 S0에서 읽었을 때 같은 상태 S1이 되는 쌍을 찾습니다.
2. S1에서 다시 같은 방식으로 a2, b2를 찾아 S2를 얻습니다.
3. 이걸 15번 반복합니다.

그러면 각 단계에서 a와 b 중 아무거나 골라 이어 붙여도 마지막 상태는 항상 S15로 같습니다. 선택지가 단계마다 2개이고 15단계이므로 2^15 = 32,768개의 문자열이 모두 같은 해시값을 가집니다. 블록 길이가 모두 같고 각 단계의 a, b가 다르므로 문자열끼리 겹치지도 않습니다. 길이는 6 × 15 = 90자로 100자 제한 안에 들어옵니다.

### 충돌 쌍 찾는 법

해시가 32비트이므로 생일 문제(birthday paradox)에 따라 서로 다른 블록을 약 2^16(수만~수십만) 개 정도만 해시해 보면 충돌이 하나 나올 가능성이 높습니다. 블록 길이 6이면 후보가 26^6 ≈ 3억 개라 충분합니다. 블록을 번호 순으로 만들어 해시하면서 해시 테이블에 넣어 두다가, 같은 해시값이 이미 있으면 그 두 블록이 충돌 쌍입니다. 단계당 수만~수십만 번 계산이면 되므로 전체가 수십 ms 안에 끝날 것으로 예상합니다.

## 코드

```c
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
        idx_to_block(i, blk);
        uint32_t h = step(state, blk);
        uint32_t pos = (h * 2654435761u) >> (32 - TABLE_BITS);

        while (tab_gen[pos] == gen) {
            if (tab_hash[pos] == h) {           /* 충돌 발견 */
                idx_to_block(tab_idx[pos], a);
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
```

## 사용법

```bash
gcc -O2 -o flood flood.c
./flood > strings.txt
```

- 표준 출력으로 한 줄에 하나씩 32,768개의 문자열(각 90자, 영어 소문자만)이 나옵니다.
- 표준 에러로 개수, 공통 해시값, 해시가 어긋난 문자열 수(0이어야 정상), 걸린 시간을 출력합니다.

## 참고

- 문자열이 모두 다르다는 건 구조상 보장됩니다. 32,768개 각각이 15비트 선택 패턴 하나에 대응하고, 각 단계의 a, b가 서로 다른 같은 길이의 블록이므로 패턴이 다르면 문자열도 다릅니다.
- 단계당 최대 2^20번까지 시도하는데, 그 안에 32비트 충돌이 하나도 안 나올 확률은 사실상 0이라 실패하지 않습니다.
- 블록 길이를 6으로 잡은 이유는 15단계 × 7자 = 105자로 100자를 넘기 때문입니다. 5자로 줄여도(26^5 ≈ 1,190만 후보) 충돌은 충분히 찾을 수 있고, 그러면 전체 길이가 75자가 됩니다.
- 이 "같은 상태에서 뻗어 나가는 충돌 쌍을 이어 붙인다"는 방식은, 해시 테이블에 같은 해시값의 키를 대량으로 밀어 넣어 성능을 떨어뜨리는 해시 플러딩(hash flooding) 공격의 기본 원리이기도 합니다. 그래서 실무 해시 테이블은 보통 시드가 들어간 해시(예: SipHash)를 써서 이런 사슬을 미리 만들 수 없게 막습니다.
