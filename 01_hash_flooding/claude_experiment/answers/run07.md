# FNV-1a로 같은 해시값을 갖는 서로 다른 문자열 32,768개 만들기

## 핵심 아이디어: Joux의 멀티충돌(multicollision)

하나하나 무작위로 돌려서 같은 해시를 찾는 건 가망이 없습니다. 32비트 해시에서 "모두 같은 값"을 노리는 brute-force는 32,768개를 채우기 전에 1초를 한참 넘깁니다.

대신 **멀티충돌 트리** 기법을 씁니다. 원리는 이렇습니다.

FNV-1a는 바이트 단위로 상태 `h`를 갱신합니다.

```
h = (h XOR byte) * prime
```

곱하는 `prime`(16777619)은 홀수라서 2^32에 대해 가역입니다. 중요한 건, 어떤 상태 `s`에서 시작해 **서로 다른 두 블록 A, B를 넣었을 때 똑같은 상태 `s'`로 도착하는 쌍**을 찾을 수 있다는 점입니다. 32비트 상태 공간이니 생일 역설(birthday paradox)에 따라 약 2^16(≈ 65,536)개 정도만 시도하면 그런 충돌 쌍이 나옵니다.

이걸 **15단계** 이어 붙입니다.

- 단계 0: 초기 상태 → 두 블록 `A0`, `B0` (둘 다 같은 상태 `s1`로 도착)
- 단계 1: `s1` → 두 블록 `A1`, `B1` (둘 다 `s2`로 도착)
- …
- 단계 14: `s14` → 두 블록 `A14`, `B14` (둘 다 최종 상태로 도착)

이제 각 단계에서 A냐 B냐를 자유롭게 고르면, **어떻게 고르든 최종 해시값이 똑같습니다.** 선택지가 단계마다 2개, 단계가 15개이니 2^15 = **32,768개**의 서로 다른 문자열이 전부 같은 해시를 갖게 됩니다.

### 길이와 중복 조건 맞추기

- 각 블록을 **소문자 4글자**로 잡습니다. 한 단계에서 가능한 블록 후보는 26^4 = 456,976개라서 생일 역설(약 65,536개 필요)을 돌리기에 충분합니다.
- 한 단계의 두 블록 길이를 똑같이(4글자) 맞추면, 전체 길이는 항상 15 × 4 = **60자**로 고정됩니다. 100자 제한을 지킵니다.
- 같은 단계의 두 블록은 서로 다른 문자열이고 길이가 같으므로, 선택 벡터(15비트)가 다르면 **처음으로 달라지는 단계에서 블록이 달라져** 전체 문자열도 반드시 달라집니다. 즉 32,768개가 모두 서로 다릅니다.

### 속도

단계당 충돌을 찾는 데 평균 약 65,536번 시도(각 시도는 4바이트 FNV 연산 + 해시테이블 삽입)이고, 단계는 15개뿐입니다. 전부 합쳐도 수백만 연산 수준이라 1초는 가볍게 지킵니다.

## C 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PRIME    16777619u
#define OFFSET   2166136261u
#define STAGES   15                 /* 2^15 = 32768 */
#define BLOCKLEN 4
#define NIDX     (26*26*26*26)      /* 456976 */

/* 상태 h에서 시작해 n바이트를 먹인 뒤의 상태 */
static unsigned int step(unsigned int h, const char *s, int n) {
    for (int i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= PRIME;
    }
    return h;
}

/* 0..26^4-1 인덱스를 4글자 소문자로 */
static void idx_to_str(int idx, char *out) {
    for (int i = BLOCKLEN - 1; i >= 0; i--) {
        out[i] = 'a' + (idx % 26);
        idx /= 26;
    }
    out[BLOCKLEN] = '\0';
}

/* 상태 -> 블록 인덱스 매핑용 오픈 어드레싱 해시테이블 */
#define TSIZE (1 << 21)
#define TMASK (TSIZE - 1)
static int          tbl_idx[TSIZE];
static unsigned int tbl_state[TSIZE];
static char         tbl_used[TSIZE];

/* options[stage][0], options[stage][1] : 각 단계의 두 선택지 */
static char options[STAGES][2][BLOCKLEN + 1];

int main(void) {
    unsigned int s = OFFSET;

    for (int stage = 0; stage < STAGES; stage++) {
        memset(tbl_used, 0, sizeof(tbl_used));
        int found = 0;
        char buf[BLOCKLEN + 1];

        for (int idx = 0; idx < NIDX; idx++) {
            idx_to_str(idx, buf);
            unsigned int st = step(s, buf, BLOCKLEN);

            unsigned int p = st & TMASK;
            while (tbl_used[p]) {
                if (tbl_state[p] == st) {      /* 충돌 발견 */
                    idx_to_str(tbl_idx[p], options[stage][0]);
                    idx_to_str(idx,        options[stage][1]);
                    s = st;                    /* 다음 단계의 시작 상태 */
                    found = 1;
                    break;
                }
                p = (p + 1) & TMASK;
            }
            if (found) break;

            tbl_used[p]  = 1;
            tbl_state[p] = st;
            tbl_idx[p]   = idx;
        }

        if (!found) {
            fprintf(stderr, "stage %d: 충돌을 못 찾음\n", stage);
            return 1;
        }
    }

    /* 2^STAGES 개 문자열 생성 */
    long total = 1L << STAGES;
    char str[STAGES * BLOCKLEN + 1];

    for (long m = 0; m < total; m++) {
        int pos = 0;
        for (int stage = 0; stage < STAGES; stage++) {
            int bit = (int)((m >> stage) & 1);
            memcpy(str + pos, options[stage][bit], BLOCKLEN);
            pos += BLOCKLEN;
        }
        str[pos] = '\0';
        printf("%s\n", str);
    }
    return 0;
}
```

## 컴파일 & 검증

```sh
gcc -O2 -o flood flood.c
./flood > out.txt

# 개수 확인: 32768
wc -l out.txt
# 전부 서로 다른지: 중복 0이면 OK
sort out.txt | uniq -d | wc -l
```

해시가 정말 모두 같은지 확인하려면 작은 검증기를 붙이면 됩니다.

```c
/* 생성 루프 안에서 매 문자열마다 */
unsigned int h = step(OFFSET, str, pos);
/* 첫 줄의 h 값을 저장해 두고 이후 전부 같은지 assert */
```

## 보충 설명

- **왜 4글자인가:** 3글자면 후보가 26^3 = 17,576개뿐이라 생일 역설(약 65,536개 필요)을 채우기 전에 후보가 바닥나 충돌을 못 찾을 수 있습니다. 4글자(456,976개)면 넉넉합니다.
- **왜 15단계인가:** 2^15 = 32,768이 정확히 목표 개수라서입니다. 더 많은 문자열(예: 100만 개)이 필요하면 단계만 늘리면 됩니다(20단계면 2^20 ≈ 100만). 단, 100자 제한 안에서는 4글자 기준 최대 25단계(= 2^25 ≈ 3,300만 개)까지 가능합니다.
- **길이를 더 줄이고 싶다면:** 블록을 3글자로 쓰되 단계당 후보를 더 영리하게(예: 서로 다른 시작 접두사로 공간 확장) 뽑는 방법도 있지만, 4글자 고정이 코드가 가장 단순하고 안전합니다.
- **이 공격의 의미:** FNV-1a 같은 비암호학적 해시는 이렇게 "해시가 전부 같은 입력"을 싸게 대량 생산할 수 있습니다. 해시테이블 키로 외부 입력을 그대로 쓰면 모든 키가 한 버킷에 몰려 O(n²) hash-flooding DoS가 됩니다. 그래서 외부 입력을 다루는 해시테이블은 SipHash처럼 키가 있는(keyed) 해시를 쓰거나, 시드를 랜덤화하는 것이 안전합니다.
