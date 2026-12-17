/* 문제 01 2차 풀이: hash31 몸풀기와 FNV-1a 다중 충돌을 파일로 씁니다.
 * 실행: ./collide warm.txt fnv.txt [블록길이] [초깃값]
 * 초깃값을 바꿔 넣으면 그 초깃값에서 충돌하는 문자열을 만듭니다(기본 2166136261). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned int u32;

static u32 step(u32 h, const char *s, int n) {
    for (int i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

static unsigned long long st = 20261217;

static u32 rnd(void) {
    st ^= st << 13;
    st ^= st >> 7;
    st ^= st << 17;
    return (u32)(st >> 16);
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

#define TB (1u << 20)
static u32 hv[TB];
static char (*str)[12];
static int used[TB];

int main(int c, char **v) {
    if (c < 3) {
        fprintf(stderr, "사용법: %s 몸풀기파일 본문파일 [블록길이] [초깃값]\n", v[0]);
        return 2;
    }
    int L = c > 3 ? atoi(v[3]) : 6;
    u32 seed = c > 4 ? (u32)strtoul(v[4], 0, 10) : 2166136261u, h = seed;
    str = malloc(sizeof(*str) * TB);
    char P[15][2][12];
    long long tries = 0;
    double t0 = now();
    for (int k = 0; k < 15; k++) {
        memset(used, 0, sizeof used);
        int found = 0;
        long long local = 0;
        while (!found) {
            char b[12];
            for (int i = 0; i < L; i++)
                b[i] = 'a' + rnd() % 26;
            u32 x = step(h, b, L);
            tries++;
            local++;
            if (local > (TB * 3) / 4) {
                printf("블록 %d: 후보를 다 써도 충돌을 못 찾음\n", k + 1);
                return 1;
            }
            for (u32 p = (x * 2654435761u) >> 12;; p = (p + 1) & (TB - 1)) {
                if (!used[p]) {
                    used[p] = 1;
                    hv[p] = x;
                    memcpy(str[p], b, L);
                    break;
                }
                if (hv[p] == x) {
                    if (memcmp(str[p], b, L)) {
                        memcpy(P[k][0], str[p], L);
                        memcpy(P[k][1], b, L);
                        found = 1;
                        h = x;
                    }
                    break;
                }
            }
        }
    }
    double t1 = now();
    static char out[32768][128];
    for (int m = 0; m < 32768; m++) {
        char *p = out[m];
        for (int k = 0; k < 15; k++) {
            memcpy(p, P[k][m >> k & 1], L);
            p += L;
        }
        *p = 0;
    }
    double t2 = now();
    int bad = 0;
    for (int m = 0; m < 32768; m++)
        if (step(seed, out[m], 15 * L) != h)
            bad++;
    double t3 = now();
    FILE *f = fopen(v[2], "w");
    for (int m = 0; m < 32768; m++)
        fprintf(f, "%s\n", out[m]);
    fclose(f);
    f = fopen(v[1], "w");
    for (int m = 0; m < 32768; m++) {
        for (int k = 0; k < 15; k++)
            fputs(m >> k & 1 ? "BB" : "Aa", f);
        fputc('\n', f);
    }
    fclose(f);
    double t4 = now();
    printf("블록 길이 %d, 시도 %lld번(블록당 평균 %.0f), 문자열 길이 %d\n", L, tries, tries / 15.0, 15 * L);
    printf("생성 %.4f초, 검증 %.4f초(불일치 %d), 파일 쓰기 %.4f초\n", t2 - t0, t3 - t2, bad, t4 - t3);
    /* 초깃값을 바꾸면 충돌이 남는가 */
    u32 other = seed ^ 0x12345678u;
    static u32 q[32768];
    int d = 0;
    for (int m = 0; m < 32768; m++)
        q[m] = step(other, out[m], 15 * L);
    for (int m = 0; m < 32768; m++) {
        int dup = 0;
        for (int j = 0; j < m && !dup; j++)
            if (q[j] == q[m])
                dup = 1;
        d += !dup;
    }
    printf("초깃값을 바꿔 다시 해시: 서로 다른 해시값 %d개(원래 1개)\n", d);
    (void)t1;
    return bad != 0;
}
