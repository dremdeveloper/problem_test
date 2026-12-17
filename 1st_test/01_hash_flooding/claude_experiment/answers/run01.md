# FNV-1a 해시값이 모두 같은 문자열 32,768개 만들기

## 핵심 아이디어

무작정 "해시값이 X인 문자열"을 32,768번 찾는 건 비효율적입니다. 대신 **교체 가능한 블록(interchangeable block)** 을 하나만 찾아서 조립하면 됩니다.

### 왜 "같은 길이 + 같은 해시"면 아무 데나 끼워도 되는가

FNV-1a 한 글자 처리는 이렇습니다.

```
h  ->  (h XOR c) * p      (p = 16777619, mod 2^32)
```

여기서 XOR는 GF(2)에서의 덧셈이고, "× p mod 2^32"는 GF(2)^32 위의 **선형 변환**(행렬 M이라 부르겠습니다)입니다. 그래서 한 글자 처리는

```
h  ->  M·h  XOR  M·c
```

이라는 **아핀 변환**이 됩니다. 길이 L짜리 문자열 전체를 처리하면

```
h_final = M^L · h_start   XOR   v(문자열)
```

꼴이 되는데, 여기서 `v`는 글자들만으로 정해지는 상수이고 `M^L·h_start` 항은 **시작 상태에만 의존**합니다.

이제 길이가 같은 두 문자열 A, B가 **표준 오프셋에서 해시값이 같다**고 합시다.

```
fnv(A) = M^L·offset XOR v(A)
fnv(B) = M^L·offset XOR v(B)
```

길이가 같으니 `M^L·offset` 항이 동일 → `fnv(A) = fnv(B)`는 곧 `v(A) = v(B)`를 뜻합니다. 그런데 `v`가 같으면 **어떤 시작 상태 `h_start`에서 시작하든** A를 처리한 결과와 B를 처리한 결과가 완전히 동일합니다(앞의 식에서 두 항 모두 같아지므로). 즉 A와 B는 긴 문자열의 **아무 위치에서나 서로 바꿔 끼워도 최종 해시가 변하지 않는** 블록입니다.

> 요약: **길이가 같고 FNV 해시가 같은 두 문자열 한 쌍만 찾으면**, 그걸 15칸에 늘어놓고 각 칸을 A/B 중 택1 하면 2^15 = 32,768개의 서로 다른 문자열이 전부 같은 해시값을 가집니다.

### 블록 한 쌍은 어떻게 찾나

32비트 해시이므로 **생일 역설**로 금방 충돌합니다. 무작위 소문자 6글자 문자열을 해시해서 테이블에 넣다 보면 평균 약 √(2^32) ≈ 65,536개쯤에서 같은 해시값을 갖는 서로 다른 두 문자열(=우리가 원하는 A, B)이 나옵니다. 6글자면 경우의 수 26^6 ≈ 3억이라 충돌 쌍이 자기 자신 중복이 아닌 진짜 쌍일 확률도 충분히 높습니다. 이 탐색은 1초는커녕 수 밀리초면 끝납니다.

길이 계산: 블록 6글자 × 15칸 = **90글자 ≤ 100** 조건도 만족합니다.

## C 코드

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint32_t fnv1a(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

#define BLOCK_LEN 6            /* 블록 한 개 길이 */
#define NBLOCKS   15           /* 2^15 = 32768 */
#define COUNT     (1u << NBLOCKS)

/* 생일 탐색용 오픈 어드레싱 해시 테이블 */
#define TBL_BITS  20
#define TBL_SIZE  (1u << TBL_BITS)
#define TBL_MASK  (TBL_SIZE - 1)

typedef struct {
    int      used;
    uint32_t hash;
    char     str[BLOCK_LEN + 1];
} Slot;

static Slot tbl[TBL_SIZE];     /* static: 스택이 아니라 BSS에 둔다(약 16MB) */

/* 결정적 xorshift64 난수 */
static uint64_t rng = 0x9E3779B97F4A7C15ULL;
static uint64_t xorshift(void) {
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return rng;
}

int main(void) {
    char A[BLOCK_LEN + 1], B[BLOCK_LEN + 1];
    char cur[BLOCK_LEN + 1];
    cur[BLOCK_LEN] = '\0';
    int found = 0;

    /* 1) 길이가 같고 해시가 같은 서로 다른 두 블록 A, B 찾기 (생일 충돌) */
    while (!found) {
        uint64_t r = xorshift();
        for (int i = 0; i < BLOCK_LEN; i++) {
            cur[i] = 'a' + (int)(r % 26);
            r /= 26;
        }
        uint32_t h = fnv1a(cur);
        uint32_t idx = h & TBL_MASK;
        while (tbl[idx].used) {
            if (tbl[idx].hash == h) {
                if (strcmp(tbl[idx].str, cur) != 0) {          /* 진짜 충돌! */
                    strcpy(A, tbl[idx].str);
                    strcpy(B, cur);
                    found = 1;
                    break;
                } else {                                       /* 같은 문자열 재생성, 무시 */
                    goto next;
                }
            }
            idx = (idx + 1) & TBL_MASK;
        }
        tbl[idx].used = 1;
        tbl[idx].hash = h;
        strcpy(tbl[idx].str, cur);
    next:;
    }

    fprintf(stderr, "found pair: A=\"%s\" B=\"%s\" hash=%u\n",
            A, B, fnv1a(A));

    /* 2) 15칸을 A/B로 채워 32768개 생성. n의 각 비트가 칸 선택 */
    char out[BLOCK_LEN * NBLOCKS + 1];
    uint32_t target = 0;
    for (uint32_t n = 0; n < COUNT; n++) {
        int pos = 0;
        for (int b = NBLOCKS - 1; b >= 0; b--) {
            const char *blk = ((n >> b) & 1u) ? B : A;
            memcpy(out + pos, blk, BLOCK_LEN);
            pos += BLOCK_LEN;
        }
        out[pos] = '\0';

        if (n == 0) target = fnv1a(out);
        printf("%s\n", out);

        /* 자체 검증 */
        if (fnv1a(out) != target) {
            fprintf(stderr, "ERROR: hash mismatch at %u\n", n);
            return 1;
        }
    }

    fprintf(stderr, "done: %u strings, length=%d, all hash=%u\n",
            COUNT, BLOCK_LEN * NBLOCKS, target);
    return 0;
}
```

### 컴파일 & 실행

```sh
cc -O2 -o flood flood.c
./flood > out.txt        # 32768줄, 각 줄 90글자
```

- 모든 줄(문자열)은 서로 다릅니다(A ≠ B라서 비트 패턴이 다르면 문자열도 다름).
- 모든 줄의 FNV-1a 해시값이 동일합니다(위 "교체 가능 블록" 원리 + 코드 안에서 매 줄 검증).
- `stderr`에 찾은 블록 쌍과 공통 해시값, 총 개수를 찍어 줍니다.

## 설계 선택 정리

- **블록 길이 6, 칸 15개 → 90글자**: 100글자 제한을 넉넉히 통과. (5글자×15=75로 더 줄일 수도 있지만, 5글자는 26^5≈1,200만이라 생일 충돌 쌍이 "같은 문자열 중복"일 확률이 조금 올라가서 안전하게 6을 택했습니다. 5글자로 해도 보통 금방 찾습니다.)
- **생일 탐색**: 32비트라 평균 6.5만 번 해시면 충돌. 1초 제한 대비 수백~수천 배 여유.
- **결정적 난수**: 시드를 고정해 실행할 때마다 재현되도록 했습니다. 매번 다른 쌍을 원하면 `rng`에 `time(NULL)` 등을 XOR 하세요.

## 한 가지 더

시작 상태와 무관하게 교체 가능하므로, 32,768개 전체 앞뒤에 공통 접두/접미사(예: `"abc"` ... `"xyz"`)를 붙여도 여전히 전부 같은 해시값을 유지합니다. 길이 제한 안에서라면 자유롭게 꾸밀 수 있습니다.
