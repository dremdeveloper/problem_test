# FNV-1a 32,768개 동일 해시 문자열 만들기

## 핵심 아이디어

FNV-1a는 바이트를 하나씩 처리하면서 내부 상태 `h`(32비트)만 들고 가는 반복형 해시입니다. 즉 **어느 지점에서든 상태 `h`가 같으면, 그 뒤에 무엇을 붙이든 최종 해시는 같아집니다.** 이 성질을 이용해 "멀티콜리전(multicollision)"을 만듭니다.

핵심은 **가젯(gadget)** 15개를 연결하는 것입니다.

- 각 가젯 위치 `i`에서 들어오는 상태 `s`는 (그 앞의 선택이 무엇이든) 항상 같은 하나의 값입니다.
- 그 상태 `s`에서 출발해 처리했을 때 **같은 출력 상태**가 되는 서로 다른 블록 두 개 `A`, `B`를 찾습니다.
- 어느 쪽을 고르든 출력 상태가 같으므로, 다음 가젯의 입력 상태도 유일하게 정해집니다.

가젯이 15개면 선택지는 `2^15 = 32768`가지이고, 모든 조합이 같은 최종 상태 = 같은 해시로 수렴합니다.

여기서 중요한 점: FNV-1a는 `(h ^ c) * M` 형태라 XOR과 곱셈이 섞여 있어서 **"상태와 무관하게 항상 충돌하는" 블록은 만들기 어렵습니다.** 하지만 우리는 그럴 필요가 없습니다. 각 가젯의 입력 상태 `s`는 **그 자리에서 딱 하나로 고정**돼 있으므로, "그 특정 `s`에서만" 충돌하는 블록 쌍 하나만 찾으면 됩니다.

## 충돌 블록 쌍 찾기 (생일 역설)

블록을 소문자 4글자로 잡으면 후보는 `26^4 = 456,976`개입니다. 이 값들을 2^32 공간에 뿌리면 충돌 기대 횟수가 약 `456976^2 / 2^33 ≈ 24`회라 거의 확실히 충돌이 존재합니다. 실제로는 해시테이블에 넣다가 **첫 충돌이 나오는 순간(대략 6~7만 개 삽입 후)** 멈추면 되므로 매우 빠릅니다.

- 문자열 길이: 가젯 15개 × 4글자 = **60글자** (≤ 100 ✔)
- 소문자만 사용 ✔
- 작업량: 가젯당 수만~수십만 연산 × 15 → 전체 1초 안쪽 ✔

## 코드

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M      16777619u
#define BASIS  2166136261u
#define TBITS  20
#define TSIZE  (1u << TBITS)
#define TMASK  (TSIZE - 1)
#define BCNT   456976          /* 26^4 */

/* 상태 h에서 블록(len바이트)을 FNV-1a로 처리 */
static unsigned int step(unsigned int h, const char* b, int len) {
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)b[i];
        h *= M;
    }
    return h;
}

/* 4글자 블록 인덱스 n -> 문자열 */
static void decode(int n, char out[5]) {
    for (int i = 0; i < 4; i++) { out[i] = 'a' + n % 26; n /= 26; }
    out[4] = '\0';
}

/* 상태 s에서 출발해 같은 출력 상태를 만드는 서로 다른 4글자 블록 쌍을 찾는다.
   찾으면 out0, out1에 채우고 공통 출력 상태를 *outstate에 담은 뒤 1 반환 */
static int find_pair(unsigned int s, char out0[5], char out1[5],
                     unsigned int* outstate) {
    static int          idx[TSIZE];   /* 비어있으면 -1, 아니면 블록 인덱스 */
    static unsigned int st [TSIZE];   /* 해당 블록의 출력 상태 */
    memset(idx, -1, sizeof(idx));

    for (int n = 0; n < BCNT; n++) {
        char b[5];
        decode(n, b);
        unsigned int h = step(s, b, 4);

        unsigned int slot = h & TMASK;
        while (idx[slot] != -1) {
            if (st[slot] == h) {              /* 충돌! (서로 다른 블록, 같은 상태) */
                decode(idx[slot], out0);
                memcpy(out1, b, 5);
                *outstate = h;
                return 1;
            }
            slot = (slot + 1) & TMASK;        /* 선형 탐사 */
        }
        idx[slot] = n;
        st[slot]  = h;
    }
    return 0;                                 /* 사실상 일어나지 않음 */
}

int main(void) {
    char g0[15][5], g1[15][5];
    unsigned int s = BASIS;                   /* 빈 문자열 처리 직후의 상태 */

    for (int i = 0; i < 15; i++) {
        unsigned int ns;
        if (!find_pair(s, g0[i], g1[i], &ns)) {
            fprintf(stderr, "가젯 %d 충돌 실패\n", i);
            return 1;
        }
        s = ns;                               /* 선택과 무관하게 다음 상태는 유일 */
    }

    /* s == 32768개 문자열 모두의 공통 해시값 */

    char buf[64];
    for (int mask = 0; mask < 32768; mask++) {
        char* p = buf;
        for (int i = 0; i < 15; i++) {
            const char* blk = ((mask >> i) & 1) ? g1[i] : g0[i];
            memcpy(p, blk, 4);
            p += 4;
        }
        *p = '\0';
        puts(buf);                            /* 60글자 문자열 출력 */
    }
    return 0;
}
```

## 검증용 코드(선택)

출력된 문자열이 정말 모두 같은 해시인지 확인하고 싶다면:

```c
unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}
```
로 모든 줄을 해싱해서 값이 전부 일치하는지, 그리고 중복 문자열이 없는지(정렬 후 비교) 보면 됩니다.

## 요약

| 항목 | 값 |
|---|---|
| 방법 | 15개 가젯 멀티콜리전 (`2^15 = 32768`) |
| 블록 | 소문자 4글자, 가젯마다 생일역설로 충돌 쌍 탐색 |
| 문자열 길이 | 60자 (≤ 100) |
| 문자 집합 | 소문자만 |
| 시간 | 가젯당 수만~수십만 해시 × 15, 1초 미만 |

- **왜 되는가:** 반복형 해시는 중간 상태만 같으면 이후가 같다. 각 가젯의 입력 상태는 하나로 고정되므로, 그 상태에서만 충돌하는 블록 쌍 하나면 충분하다.
- **주의:** FNV-1a는 XOR·곱셈이 섞여 "상태 무관 충돌 블록"은 없다. 그래서 가젯별로(입력 상태가 바뀔 때마다) 충돌을 새로 찾는 것이 포인트다.
