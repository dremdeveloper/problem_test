# FNV-1a 해시 충돌 32,768개 만들기

## 핵심 아이디어

FNV-1a는 한 글자씩 상태 `h`를 갱신하는 함수입니다.

```
h = (h ^ c) * PRIME
```

여기서 중요한 성질은 **상태만 같으면 그 뒤는 똑같이 흘러간다**는 점입니다. 즉 어떤 시작 상태 `s`에서 서로 다른 두 문자열 `A`, `B`를 먹였을 때 결과 상태가 같아지면(`feed(s, A) == feed(s, B)`), 그 뒤에 무엇을 붙이든 두 경로의 최종 해시는 영원히 같습니다.

이걸 이용한 전략이 **단계별 충돌 사슬(chained collision)** 입니다.

1. 시작 상태 `s0`에서, 길이가 같은 서로 다른 두 블록 `A1`, `B1`을 찾습니다. 단, `feed(s0, A1) == feed(s0, B1) == s1` 이 되도록.
2. 다시 `s1`에서 `A2`, `B2`를 찾아 `feed(s1, A2) == feed(s1, B2) == s2`.
3. 이렇게 15단계를 만듭니다.

그러면 각 단계에서 A냐 B냐를 독립적으로 고를 수 있고, 어떤 조합을 고르든 상태는 항상 `s0 → s1 → s2 → ... → s15`로 수렴합니다. 선택지가 단계마다 2개, 15단계이므로 **2^15 = 32,768개**의 서로 다른 문자열이 모두 같은 최종 해시 `s15`를 갖게 됩니다.

각 단계에서 "같은 상태로 떨어지는 두 블록 찾기"는 전형적인 **생일 역설(birthday) 충돌 탐색**입니다. 32비트 해시이므로 한 단계당 대략 2^16개 정도의 후보만 돌려 봐도 충돌 쌍이 거의 확실히 나옵니다.

블록 길이를 5글자로 잡으면 전체 문자열 길이는 `15 × 5 = 75자`로 100자 이하 조건을 만족하고, 전부 영어 소문자입니다.

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define PRIME  16777619u
#define BASIS  2166136261u

#define L       5        /* 한 블록의 글자 수 (15*5 = 75자 <= 100) */
#define STAGES  15       /* 2^15 = 32768 */
#define TRIALS  400000u  /* 단계마다 돌려 볼 후보 수 (충돌 확보용) */

/* 원래 FNV-1a (검증용) */
unsigned int fnv1a(const char* s) {
    unsigned int h = BASIS;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= PRIME;
    }
    return h;
}

/* 상태 h에서 id(26진수)로 만든 길이 L 블록을 먹인 결과 상태.
   out != NULL 이면 그 블록 문자열도 out에 기록 */
static uint32_t feed_block(uint32_t h, uint32_t id, char *out) {
    for (int j = 0; j < L; j++) {
        unsigned char c = (unsigned char)('a' + id % 26);
        id /= 26;
        if (out) out[j] = (char)c;
        h ^= c;
        h *= PRIME;
    }
    return h;
}

typedef struct { uint32_t state; uint32_t id; } Entry;

static int cmp_entry(const void *pa, const void *pb) {
    uint32_t a = ((const Entry*)pa)->state;
    uint32_t b = ((const Entry*)pb)->state;
    return (a < b) ? -1 : (a > b) ? 1 : 0;
}

int main(void) {
    static char A[STAGES][L];   /* 각 단계의 두 블록 */
    static char B[STAGES][L];

    Entry *arr = malloc(sizeof(Entry) * TRIALS);
    if (!arr) { perror("malloc"); return 1; }

    uint32_t s = BASIS;  /* 현재 상태 */

    /* --- 15단계에 걸쳐 충돌 쌍 찾기 --- */
    for (int stage = 0; stage < STAGES; stage++) {
        for (uint32_t id = 0; id < TRIALS; id++) {
            arr[id].state = feed_block(s, id, NULL);
            arr[id].id    = id;
        }
        qsort(arr, TRIALS, sizeof(Entry), cmp_entry);

        uint32_t idA = 0, idB = 0;
        int found = 0;
        for (uint32_t i = 1; i < TRIALS; i++) {
            if (arr[i].state == arr[i - 1].state) {
                idA = arr[i - 1].id;
                idB = arr[i].id;      /* id가 다르므로 두 블록은 서로 다름 */
                found = 1;
                break;
            }
        }
        if (!found) {
            fprintf(stderr, "stage %d: 충돌 못 찾음 — TRIALS를 늘리세요\n", stage);
            free(arr);
            return 1;
        }

        uint32_t next  = feed_block(s, idA, A[stage]);
        uint32_t check = feed_block(s, idB, B[stage]);
        /* next == check 임이 보장됨 */
        (void)check;
        s = next;  /* 다음 단계의 시작 상태 */
    }
    free(arr);

    uint32_t target = s;  /* 모든 문자열이 가질 공통 해시 */
    fprintf(stderr, "target hash = %u (0x%08x)\n", target, target);

    /* --- 2^15개 조합을 모두 출력 --- */
    /* 출력 버퍼에 모아 한 번에 쓰기 (속도) */
    size_t linelen = (size_t)STAGES * L + 1;          /* 75 + 개행 */
    size_t total   = ((size_t)1 << STAGES) * linelen; /* 32768 * 76 */
    char *buf = malloc(total);
    if (!buf) { perror("malloc"); return 1; }

    char *p = buf;
    for (uint32_t mask = 0; mask < (1u << STAGES); mask++) {
        for (int stage = 0; stage < STAGES; stage++) {
            const char *blk = (mask & (1u << stage)) ? B[stage] : A[stage];
            memcpy(p, blk, L);
            p += L;
        }
        *p++ = '\n';
    }
    fwrite(buf, 1, (size_t)(p - buf), stdout);

    /* (선택) 검증: 앞의 몇 개가 정말 같은 해시인지 확인 */
    {
        char one[STAGES * L + 1];
        char *q = one;
        for (int stage = 0; stage < STAGES; stage++) { memcpy(q, A[stage], L); q += L; }
        *q = '\0';
        fprintf(stderr, "sample fnv1a = %u (target와 같아야 함)\n", fnv1a(one));
    }

    free(buf);
    return 0;
}
```

## 왜 조건을 다 만족하는가

- **서로 다른 문자열**: 블록 길이가 모두 `L=5`로 고정이라, 어떤 두 조합도 처음으로 선택이 갈리는 단계에서 블록 문자열 자체가 달라집니다(`A[stage] != B[stage]`, id가 다르므로). 따라서 32,768개가 전부 서로 다릅니다.
- **같은 해시**: 각 단계의 두 선택지가 같은 상태로 수렴하도록 만들었으므로, 조합과 무관하게 최종 상태 = `target`. 모두 같은 해시입니다.
- **영어 소문자 / 길이 ≤ 100**: 각 글자는 `'a' + id%26`, 길이는 `15 × 5 = 75자`.
- **1초 이내**: 핵심 비용은 `15단계 × 40만 후보`의 해시 계산(약 600만 블록, 3천만 글자 연산)과 40만 원소짜리 `qsort` 15번뿐입니다. 보통 수백 밀리초 안에 끝납니다.

## 메모 (파라미터 감각)

32비트 해시에서 한 단계 충돌 확률은 후보 수 `T`에 대해 대략 `1 - exp(-T²/2^33)` 입니다.

- `T = 400,000`이면 단계당 기대 충돌 수가 약 18개라 사실상 100% 발견됩니다.
- 그래도 혹시 한 단계에서 못 찾으면 `TRIALS`를 키우면 됩니다.
- 길이에 더 여유를 두려면 `L`을 4로 줄여도 됩니다(그러면 60자). 다만 `26^L > TRIALS` 조건은 지켜야 각 id가 서로 다른 블록이 됩니다 (`26^4 = 456,976 > 400,000`이라 `L=4`도 가능).

이런 식으로 "원하는 만큼" 충돌을 양산할 수 있다는 점이 바로 FNV 같은 비암호학적 해시가 해시 플러딩(hash flooding) 공격에 취약한 이유이기도 합니다. 외부 입력을 키로 쓰는 해시 테이블에는 SipHash처럼 키가 있는 해시를 쓰는 게 안전합니다.
