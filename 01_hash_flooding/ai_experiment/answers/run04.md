## 핵심 아이디어: Joux 멀티콜리전

무작정 문자열을 뽑아 해시가 target 하나로 몰리길 기대하는 방식(생일 공격)은 안 됩니다. 특정 값 하나에 32,768개를 몰아넣으려면 해시 공간 2³²에 비해 턱없이 많은 시도가 필요하거든요.

대신 **Joux의 멀티콜리전 기법**(2004)을 쓰면 충돌 쌍 15개만 찾아서 2¹⁵ = 32,768개를 공짜로 얻을 수 있습니다. 왜 되는지부터 봅시다.

### 왜 되는가

FNV-1a는 바이트 하나를 처리할 때 상태 `h`를 이렇게 바꿉니다.

```
h = (h ^ byte) * PRIME
```

여기서 `PRIME = 16777619`은 홀수라 2³² 기준으로 역원이 있습니다. 즉 "바이트(또는 문자열) 한 블록을 덧붙이는 연산"은 상태 공간 위에서 **전단사(bijection)**입니다. 이 성질을 이용해 블록을 **사슬처럼** 엮습니다.

1. 시작 상태(offset basis)에서 출발해, **서로 다른** 두 블록 `A₀`, `B₀`가 **같은 상태 `s₁`로** 도착하는 쌍을 찾습니다.
2. 이제 `s₁`에서 출발해, 같은 상태 `s₂`로 도착하는 쌍 `A₁`, `B₁`을 찾습니다.
3. 이걸 15번 반복해 `s₁ → s₂ → … → s₁₅`까지 이어붙입니다.

그러면 각 블록마다 A냐 B냐를 **독립적으로** 고를 수 있습니다. 어떤 조합을 고르든 매 블록 경계에서 상태가 하나로 합류하기 때문에, 최종 상태는 항상 `s₁₅`로 같습니다. 선택지가 블록당 2개, 블록이 15개니까 2¹⁵ = 32,768개의 서로 다른 문자열이 전부 같은 해시값을 가집니다.

### 블록 하나 찾는 비용

각 블록은 주어진 상태에서 출발하는 "생일 충돌" 한 번입니다. 공간이 2³²이므로 첫 충돌까지 기대 후보 수는 √(π·2³²/2) ≈ **약 8.2만 개**. 블록 15개면 총 약 120만 번의 블록 해시 + 테이블 조회로, 1초는커녕 수 밀리초~수십 밀리초면 끝납니다.

블록 길이는 5로 잡습니다. 소문자 길이-5 문자열은 26⁵ ≈ 1,188만 개라 충돌(8만 근방)보다 한참 많아 여유 있고, 최종 문자열 길이는 15 × 5 = **75자 ≤ 100자** 조건도 만족합니다. (길이 4로 하면 26⁴ ≈ 45만 개라 거의 되긴 하지만 드물게 후보가 모자랄 수 있어 5가 안전합니다.)

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define PRIME   16777619u
#define OFFSET  2166136261u
#define BLKLEN  5        /* 블록 하나의 길이 */
#define NBLOCKS 15       /* 2^15 = 32768 */

/* 상태 h에서 시작해 길이 len 블록을 처리한 FNV-1a 상태 */
static inline uint32_t fnv_block(uint32_t h, const char *blk, int len) {
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)blk[i];
        h *= PRIME;
    }
    return h;
}

/* 인덱스 -> 길이 BLKLEN의 소문자 문자열(26진법 인코딩, 단사) */
static void make_block(uint64_t idx, char *out) {
    for (int i = BLKLEN - 1; i >= 0; i--) {
        out[i] = 'a' + (char)(idx % 26);
        idx /= 26;
    }
}

/* state -> 후보 인덱스 를 담는 오픈 어드레싱 해시테이블 */
#define TSIZE (1u << 22)   /* 4,194,304 슬롯, 로드팩터 매우 낮음 */
#define TMASK (TSIZE - 1)

typedef struct { uint32_t state; uint32_t idx; uint8_t used; } Slot;
static Slot table[TSIZE];

/* start 상태에서 서로 다른 두 블록이 같은 상태로 가는 쌍을 찾는다.
   두 블록을 a, b에 쓰고, 공통 도착 상태를 반환한다. */
static uint32_t find_pair(uint32_t start, char *a, char *b) {
    memset(table, 0, sizeof(table));
    char blk[BLKLEN];
    for (uint64_t idx = 0; ; idx++) {
        make_block(idx, blk);
        uint32_t st   = fnv_block(start, blk, BLKLEN);
        uint32_t slot = st & TMASK;
        while (table[slot].used) {
            if (table[slot].state == st) {       /* 충돌! */
                make_block(table[slot].idx, a);  /* 먼저 들어온 블록 */
                memcpy(b, blk, BLKLEN);          /* 지금 블록 (인덱스 다름 → 내용 다름) */
                return st;
            }
            slot = (slot + 1) & TMASK;           /* 선형 탐사 */
        }
        table[slot].used  = 1;
        table[slot].state = st;
        table[slot].idx   = (uint32_t)idx;
    }
}

int main(void) {
    char A[NBLOCKS][BLKLEN];
    char B[NBLOCKS][BLKLEN];

    /* 1) 15개의 충돌 쌍을 사슬로 엮는다 */
    uint32_t h = OFFSET;
    for (int i = 0; i < NBLOCKS; i++)
        h = find_pair(h, A[i], B[i]);
    /* 이제 h = 32768개 문자열 전부의 최종 해시값 */

    /* 2) 2^15 조합을 모두 출력한다 */
    char s[NBLOCKS * BLKLEN + 1];
    for (uint32_t mask = 0; mask < (1u << NBLOCKS); mask++) {
        int pos = 0;
        for (int i = 0; i < NBLOCKS; i++) {
            const char *blk = (mask & (1u << i)) ? B[i] : A[i];
            memcpy(s + pos, blk, BLKLEN);
            pos += BLKLEN;
        }
        s[pos] = '\0';
        puts(s);
    }

    fprintf(stderr, "공통 해시값 = %u, 문자열 길이 = %d\n", h, NBLOCKS * BLKLEN);
    return 0;
}
```

컴파일·실행:

```
gcc -O2 -o flood flood.c
./flood > out.txt          # 32768줄, 각 75자
```

## 정리

- **정확성**: 각 블록 경계에서 두 선택지가 같은 상태로 합류하므로, 2¹⁵개 조합 모두 최종 상태가 `h`로 동일합니다. 블록마다 두 선택지가 서로 다른 문자열(인덱스가 다름 → 26진법 인코딩상 내용이 다름)이므로 32,768개 문자열은 모두 서로 다릅니다.
- **제약 충족**: 소문자만, 길이 75자(≤ 100), 생성 시간은 충돌 탐색 약 120만 회 + 테이블 memset 몇 번이라 1초를 훨씬 밑돕니다.
- `table`이 약 32MB라 전역 배열로 뒀습니다. 스택이 아니라 괜찮습니다.

덧붙이면, 이 공격이 통한다는 사실 자체가 FNV-1a를 해시테이블·HashDoS 방어 용도로 그대로 쓰면 안 되는 이유입니다. 공격자가 키를 고를 수 있는 상황이라면 SipHash처럼 키가 들어간(keyed) 해시를 쓰는 편이 안전합니다.
