/*
 * 문제 01 몸풀기: 31 다항식 해시에서 해시값이 같은 문자열 32,768개 만들기
 *
 * 'Aa'와 'BB'는 65*31 + 97 = 66*31 + 66 = 2112로 해시값이 같습니다.
 * 두 블록 중 하나를 15번 골라 이어 붙이면 2^15 = 32,768개의 30자 문자열이
 * 모두 같은 해시값을 가집니다.
 *
 * 함께 확인하는 것: 초깃값에 시드를 넣는 방어가 이 해시에서 통하는가?
 */
#include <stdio.h>
#include <string.h>

/* 원고 A_1_1과 같은 함수 */
unsigned int hash31(const char* s) {
    unsigned int h = 0;
    while (*s) {
        h = h * 31 + (unsigned char)*s++;
    }
    return h;
}

/* 초깃값을 시드로 바꾼 방어용 함수 */
unsigned int hash31_seed(const char* s, unsigned int seed) {
    unsigned int h = seed;
    while (*s) {
        h = h * 31 + (unsigned char)*s++;
    }
    return h;
}

/* 번호 m의 비트 15개를 보고 블록을 골라 30자 문자열을 만듭니다. */
void make_string(int m, char* out) {
    for (int i = 0; i < 15; i++) {
        memcpy(out + 2 * i, ((m >> i) & 1) ? "BB" : "Aa", 2);
    }
    out[30] = '\0';
}

int main(int argc, char** argv) {
    /* --print를 주면 문자열 32,768개를 표준 출력에, 확인 결과는 표준 오류에 씁니다. */
    int print = argc > 1 && strcmp(argv[1], "--print") == 0;
    FILE* info = print ? stderr : stdout;
    char s[31];

    fprintf(info, "hash31(\"Aa\") = %u, hash31(\"BB\") = %u\n", hash31("Aa"), hash31("BB"));

    /* 32,768개 모두 해시값이 같은지 확인 */
    make_string(0, s);
    unsigned int first = hash31(s);
    int same = 1;
    for (int m = 1; m < 32768; m++) {
        make_string(m, s);
        if (hash31(s) != first) same = 0;
    }
    fprintf(info, "31 해시: 문자열 32768개의 해시값이 모두 %s (값 %u)\n", same ? "같음" : "다름", first);

    /* 시드 방어 확인 1: 공격용 문자열(모두 30자)에 시드를 넣어도 여전히 같은가 */
    unsigned int seeds[] = {777u, 123456789u, 4000000000u};
    for (int k = 0; k < 3; k++) {
        make_string(0, s);
        unsigned int f = hash31_seed(s, seeds[k]);
        int ok = 1;
        for (int m = 1; m < 32768; m++) {
            make_string(m, s);
            if (hash31_seed(s, seeds[k]) != f) ok = 0;
        }
        fprintf(info, "시드 %u: 30자 공격 문자열 32768개가 %s\n", seeds[k], ok ? "여전히 모두 같음" : "흩어짐");
    }

    /* 시드 방어 확인 2: 해시값이 같지만 길이가 다른 두 문자열은 어떤가
     * "yqthkat"(7자)와 "rdejrm"(6자)은 시드 없이 해시값이 같습니다(생일 문제 방식으로 찾은 쌍).
     * 시드를 넣으면 seed * 31^길이가 더해지는데, 길이가 다르면 더해지는 값이 달라 충돌이 풀립니다.
     */
    const char* a = "yqthkat";
    const char* b = "rdejrm";
    fprintf(info, "길이가 다른 충돌 쌍 %s, %s: 시드 없음 %u, %u\n", a, b, hash31(a), hash31(b));
    fprintf(info, "  시드 777: %u, %u (%s)\n", hash31_seed(a, 777), hash31_seed(b, 777),
           hash31_seed(a, 777) == hash31_seed(b, 777) ? "같음" : "다름");
    if (print) {
        for (int m = 0; m < 32768; m++) { make_string(m, s); puts(s); }
    }
    return 0;
}
