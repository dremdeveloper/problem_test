# FNV-1a 해시 충돌 문자열 32,768개 만들기

## 핵심 아이디어

무턱대고 아무 문자열이나 만들어서 특정 해시값(32비트)에 맞추려고 하면, 하나 맞출 확률이 2⁻³²이라 32,768개를 찾으려면 사실상 2⁴⁷번쯤 시도해야 합니다. 1초 안에는 절대 못 끝냅니다. 구조를 이용해야 합니다.

FNV-1a의 한 바이트 처리 과정은 이렇습니다.

```
h ← (h XOR c) × P        (P = 16777619, 32비트 안에서)
```

여기서 중요한 성질 두 가지가 있습니다.

1. **× P 는 32비트 안에서 1:1 대응(가역)입니다.** P가 홀수라서 2³²에 대한 역원이 존재하기 때문입니다. 즉 서로 다른 입력은 곱한 뒤에도 서로 다릅니다.
2. 그래서 해시 전체는 **상태(state) 머신**으로 볼 수 있습니다. 어떤 상태 `s`에서 출발해 문자열 조각 하나를 먹이면 다음 상태가 결정됩니다.

이 점을 이용한 전략이 **"수렴하는 조각 쌍(collision gadget) 이어 붙이기"** 입니다.

- 현재 상태가 `s`로 고정되어 있다고 합시다.
- 길이가 같은 **서로 다른 두 조각** `A`, `B`를 찾되, `s`에 `A`를 먹인 결과 상태와 `s`에 `B`를 먹인 결과 상태가 **똑같아지도록** 고릅니다. 즉 두 조각이 상태 `s`를 **같은 상태 `s'`로 수렴**시킵니다.
- 두 갈래 모두 `s'`로 모였으니, 다음 단계에서도 출발 상태가 똑같이 `s'`입니다. 그래서 `s'`에 대해 또 한 쌍 `A'`, `B'`를 찾아 이어 붙일 수 있습니다.

이 "한 쌍 찾아 붙이기"를 **15번** 반복하면, 각 단계에서 조각을 둘 중 하나로 고르는 독립 선택이 15번 생기므로 조합의 수가 **2¹⁵ = 32,768개**가 됩니다. 그리고 매 단계가 같은 상태로 수렴하니 **최종 상태(=해시값)는 전부 동일**합니다.

각 단계의 조각 위치가 고정 길이라 선택 벡터가 다르면 문자열도 반드시 달라지므로, 32,768개는 모두 서로 다릅니다.

## 한 쌍은 어떻게 찾나 — 생일 문제

고정된 상태 `s`에서 길이 4짜리 소문자 조각을 전부 돌려 봅니다. 26⁴ = 456,976가지입니다. 결과 상태를 해시 테이블에 넣다가 **이미 나온 상태가 또 나오면**(= 서로 다른 두 조각이 같은 상태로 수렴) 그게 바로 한 쌍입니다.

생일 문제로 기대 충돌 수를 계산하면 456,976² / (2 × 2³²) ≈ **24개** 정도라, 길이 4면 충돌이 사실상 100% 나옵니다. 한 단계에 약 46만 번, 15단계 해도 700만 번 수준이라 1초는 여유입니다.

문자열 길이는 4 × 15 = **60자**로 100자 제한 안에 들어옵니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define PRIME   16777619u
#define BASIS   2166136261u
#define GLEN    4                 /* 조각 길이 */
#define LEVELS  15                /* 2^15 = 32768 */
#define NSTR    (1u << LEVELS)
#define TBITS   20                /* 해시 테이블 크기 2^20 */
#define TSIZE   (1u << TBITS)

/* 상태 h에서 길이 GLEN 조각 g를 먹였을 때의 다음 상태 */
static uint32_t stepg(uint32_t h, const char *g) {
    for (int i = 0; i < GLEN; i++) {
        h ^= (unsigned char)g[i];
        h *= PRIME;
    }
    return h;
}

/* 0..26^GLEN-1 번호를 'a'~'z' 조각 문자열로 변환 (26진수) */
static void idx_to_gadget(uint32_t idx, char *out) {
    for (int i = GLEN - 1; i >= 0; i--) {
        out[i] = (char)('a' + idx % 26);
        idx /= 26;
    }
}

int main(void) {
    static uint32_t key[TSIZE];      /* 결과 상태 */
    static uint32_t val[TSIZE];      /* 조각 번호 + 1, 0 = 빈 칸 */
    static char A[LEVELS][GLEN];     /* 각 단계의 조각 선택지 0 */
    static char B[LEVELS][GLEN];     /* 각 단계의 조각 선택지 1 */
    const uint32_t TOTAL = 456976u;  /* 26^4 */

    uint32_t s = BASIS;              /* 현재 상태, 처음엔 FNV 초기값 */

    for (int lvl = 0; lvl < LEVELS; lvl++) {
        memset(val, 0, sizeof(val)); /* 테이블 초기화 */
        uint32_t i1 = 0, i2 = 0;
        int found = 0;

        for (uint32_t idx = 0; idx < TOTAL && !found; idx++) {
            char g[GLEN];
            idx_to_gadget(idx, g);
            uint32_t st = stepg(s, g);

            /* 곱셈 해시로 슬롯 결정 후 선형 탐사 */
            uint32_t slot = (st * 2654435761u) >> (32 - TBITS);
            while (val[slot]) {
                if (key[slot] == st) {           /* 같은 상태 재등장 = 충돌! */
                    i1 = val[slot] - 1;          /* 먼저 나온 조각 */
                    i2 = idx;                    /* 지금 조각 */
                    found = 1;
                    break;
                }
                slot = (slot + 1) & (TSIZE - 1);
            }
            if (!found) { key[slot] = st; val[slot] = idx + 1; }
        }

        if (!found) {                            /* 길이 4에선 거의 안 일어남 */
            fprintf(stderr, "level %d: 충돌을 못 찾음\n", lvl);
            return 1;
        }

        idx_to_gadget(i1, A[lvl]);
        idx_to_gadget(i2, B[lvl]);
        s = stepg(s, A[lvl]);   /* stepg(s, B[lvl]) 와 값이 같음 → 다음 상태 */
    }

    /* 이제 s 는 모든 문자열이 가지게 될 공통 해시값 */

    static char out[GLEN * LEVELS + 1];
    out[GLEN * LEVELS] = '\0';
    for (uint32_t n = 0; n < NSTR; n++) {
        for (int lvl = 0; lvl < LEVELS; lvl++) {
            /* n의 lvl번째 비트로 A/B 중 하나 선택 */
            const char *g = ((n >> lvl) & 1u) ? B[lvl] : A[lvl];
            memcpy(out + lvl * GLEN, g, GLEN);
        }
        puts(out);
    }

    fprintf(stderr, "생성 %u개, 공통 해시 = %u\n", NSTR, s);
    return 0;
}
```

컴파일·실행:

```sh
cc -O2 -o flood flood.c
./flood > strings.txt     # 32768줄, 각 60자, 모두 같은 FNV-1a 해시
```

## 보충 설명

- `puts`로 표준출력에 2MB 남짓 찍는 것은 1초 제약과 무관할 만큼 빠릅니다. 파일로 바로 받고 싶으면 위처럼 리다이렉트하세요.
- 검산을 하고 싶으면, 출력된 각 줄에 문제에 주어진 `fnv1a()`를 돌려 전부 같은 값(프로그램이 stderr로 찍어 주는 "공통 해시" 값)인지 확인하면 됩니다. 구조상 항상 일치합니다.
- 더 짧게 만들고 싶다면 조각 길이를 3으로 줄여 볼 수 있는데(26³ = 17,576), 이때 기대 충돌 수가 약 0.036개로 거의 안 나오므로 권하지 않습니다. 길이 4가 "충돌이 확실히 나면서도 충분히 빠른" 균형점입니다. 길이 2짜리 조각으로 상태 무관하게 수렴시키는 건 × P 가 1:1 대응이라 불가능합니다(XOR 한 바이트가 다르면 곱한 뒤에도 반드시 달라짐).
- 이 기법은 사실상 해시 플러딩(hash flooding) 공격의 원리입니다. 그래서 외부 입력을 키로 쓰는 해시 테이블에는 FNV 같은 비밀 없는 해시 대신 SipHash처럼 키가 들어간 해시를 쓰는 것이 안전합니다.
