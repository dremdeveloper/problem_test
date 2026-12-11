# FNV-1a 해시 충돌 문자열 32,768개 만들기

## 핵심 아이디어: "블록 단위 충돌 사슬"

무작정 문자열을 만들어 보면서 해시가 같은 것만 골라내는 방식(brute force)은 32,768개를 모으기엔 턱없이 느립니다. 대신 FNV-1a의 **상태 전이 구조**를 이용하면 1초는커녕 눈 깜짝할 사이에 끝낼 수 있습니다.

FNV-1a는 문자 하나를 먹을 때마다 이런 식으로 내부 상태 `h`를 바꿉니다.

```
h = (h ^ c) * 16777619
```

여기서 중요한 성질은, **"지금 상태 `h`에서 어떤 짧은 블록(예: 4글자)을 먹였을 때 나오는 다음 상태"** 가 블록마다 정해진다는 점입니다. 그러면 다음과 같은 전략이 통합니다.

1. 현재 상태 `h`에서 출발해, **서로 다른 두 개의 4글자 블록** `A`, `B`를 찾습니다. 단, 둘 다 `h`를 똑같은 다음 상태 `h'`로 보내야 합니다. (즉 `fnv_step4(h, A) == fnv_step4(h, B)`)
2. 이 지점에서는 `A`를 쓰든 `B`를 쓰든, 처리 후 상태가 똑같이 `h'`가 됩니다. → **자유 선택지 1비트**가 생깁니다.
3. 이제 상태 `h'`를 기준으로 다시 블록 쌍 `(A', B')`을 찾습니다. 이렇게 **15번** 반복합니다.

그러면 각 자리에서 두 블록 중 하나를 고르는 15번의 독립적인 선택이 생기고, 가능한 조합은 `2^15 = 32,768`개입니다. 어떤 조합을 고르든 각 자리를 지난 뒤의 상태가 항상 똑같은 값으로 고정되므로 **최종 해시값이 전부 동일**합니다.

### 왜 블록을 4글자로 잡는가

"상태 `h`에서 같은 다음 상태로 가는 두 블록"을 찾는 건 생일 문제(birthday problem)입니다. 상태 공간은 `2^32`이고, 4글자 소문자 블록은 `26^4 = 456,976`개입니다. 이 정도면 같은 다음 상태로 가는 쌍이 기댓값으로 약 24개 생기므로(≈ `456976² / 2 / 2³²`), 충돌 쌍을 못 찾을 확률은 사실상 0입니다. (3글자 `26³ = 17,576`은 충돌 기댓값이 0.02 수준이라 위험합니다. 그래서 4글자를 씁니다.)

- 문자열 길이: `4글자 × 15자리 = 60자` → 100자 이하 조건 OK
- 모든 문자열이 서로 다름: 각 자리가 고정 폭(4글자)이고 두 선택지가 서로 다른 블록이므로, 선택 조합이 다르면 문자열도 반드시 다릅니다.
- 연산량: 자리당 최대 `456,976`개 블록 해시 계산 × 15자리 ≈ 700만 회. 1초는 여유롭습니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BLKLEN   4u
#define NBLK     (26u*26u*26u*26u)   /* 456,976 : 4글자 소문자 블록 개수 */
#define POSITS   15                  /* 2^15 = 32768 이 되도록 15자리 */
#define TBITS    21u
#define TSIZE    (1u << TBITS)       /* 해시셋 크기 2,097,152 (NBLK보다 큼) */
#define TMASK    (TSIZE - 1u)

/* 충돌 탐색용 오픈 어드레싱 해시셋 */
static uint32_t keyState[TSIZE];  /* 블록을 먹인 뒤의 상태 */
static uint32_t keyIdx[TSIZE];    /* 그 상태를 만든 블록의 인덱스 */
static uint8_t  used[TSIZE];      /* 슬롯 사용 여부 */

/* 문자 하나에 대한 FNV-1a 한 스텝 */
static inline uint32_t step(uint32_t h, unsigned c) {
    h ^= c;
    h *= 16777619u;
    return h;
}

/* 상태 cur 에서 블록(idx 번째 4글자)을 먹였을 때의 다음 상태.
   out 이 NULL 이 아니면 그 4글자를 out 에 기록한다. */
static uint32_t apply_block(uint32_t cur, uint32_t idx, char out[BLKLEN]) {
    char b[BLKLEN];
    uint32_t t = idx;
    for (int k = (int)BLKLEN - 1; k >= 0; k--) { /* 26진수 4자리로 분해 */
        b[k] = (char)('a' + (t % 26u));
        t /= 26u;
    }
    uint32_t h = cur;
    for (unsigned k = 0; k < BLKLEN; k++)
        h = step(h, (unsigned char)b[k]);
    if (out) memcpy(out, b, BLKLEN);
    return h;
}

int main(void) {
    uint32_t cur = 2166136261u;            /* FNV-1a 초기 상태 */
    char opt0[POSITS][BLKLEN];             /* 각 자리의 선택지 0 */
    char opt1[POSITS][BLKLEN];             /* 각 자리의 선택지 1 */

    for (int pos = 0; pos < POSITS; pos++) {
        memset(used, 0, sizeof(used));
        uint32_t idx0 = 0, idx1 = 0, nextState = 0;
        int found = 0;

        for (uint32_t idx = 0; idx < NBLK; idx++) {
            uint32_t ns = apply_block(cur, idx, NULL);
            uint32_t slot = ns & TMASK;

            /* 같은 다음 상태 ns 가 이미 있으면 충돌 쌍 발견 */
            while (used[slot]) {
                if (keyState[slot] == ns) {
                    idx0 = keyIdx[slot];
                    idx1 = idx;
                    nextState = ns;
                    found = 1;
                    break;
                }
                slot = (slot + 1u) & TMASK;
            }
            if (found) break;

            used[slot] = 1;
            keyState[slot] = ns;
            keyIdx[slot] = idx;
        }

        if (!found) {   /* 확률상 거의 일어나지 않음 */
            fprintf(stderr, "pos %d 에서 충돌을 못 찾았습니다\n", pos);
            return 1;
        }

        apply_block(cur, idx0, opt0[pos]);
        apply_block(cur, idx1, opt1[pos]);
        cur = nextState;   /* 두 선택지 모두 이 상태로 수렴 → 다음 자리의 기준 상태 */
    }

    /* 이제 cur 이 모든 문자열이 공유할 최종 해시값.
       2^15 = 32768 가지 선택 조합을 그대로 출력한다. */
    char buf[POSITS * BLKLEN + 1];
    buf[POSITS * BLKLEN] = '\0';

    for (uint32_t mask = 0; mask < 32768u; mask++) {
        for (int pos = 0; pos < POSITS; pos++) {
            const char *src = ((mask >> pos) & 1u) ? opt1[pos] : opt0[pos];
            memcpy(buf + pos * BLKLEN, src, BLKLEN);
        }
        puts(buf);
    }
    return 0;
}
```

## 검증용 덤으로

생성된 문자열이 정말 전부 같은 해시인지 확인하고 싶다면, 아래 함수로 몇 개 찍어 보면 됩니다. 프로그램이 출력하는 60글자 문자열 전부가 동일한 `fnv1a()` 값을 가집니다.

```c
unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}
```

## 요약

- FNV-1a는 문자를 한 글자씩 먹으며 32비트 상태를 갱신하는 함수라, "같은 상태에서 같은 다음 상태로 가는 블록 쌍"을 찾아 15번 이어 붙이면 `2^15 = 32,768`개의 자유 조합이 생깁니다.
- 4글자 블록(`26^4 ≈ 45만`)이면 생일 문제상 매 자리에서 충돌 쌍이 확실히 발견됩니다.
- 결과 문자열은 60자, 모두 서로 다르고 해시값이 전부 같으며, 계산량은 수백만 번 수준이라 1초 안에 끝납니다.
