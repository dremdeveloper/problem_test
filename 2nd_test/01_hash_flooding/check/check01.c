/*
 * 문제 01 확인 도구
 *
 * 본 문제: ./check01 파일
 *   파일의 한 줄에 문자열 하나씩. 다음을 모두 만족하면 통과입니다.
 *   - 서로 다른 문자열이 32,768개 이상
 *   - 모든 문자열이 영어 소문자로만 이루어지고 길이가 1 ~ 100자
 *   - 모든 문자열의 FNV-1a 해시값이 같음
 * 몸풀기:  ./check01 --hash31 파일
 *   - 서로 다른 문자열이 30,001개 이상(3만 개 넘게)
 *   - 모든 문자열의 31 다항식 해시값이 같음(글자 종류와 길이는 따지지 않되 한 줄 1,000자까지)
 *
 * 1초 조건은 이 도구가 잴 수 없으므로, 문자열을 만드는 프로그램의 실행 시간을 따로 재서 함께 냅니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 1000

static unsigned int fnv1a(const char *s)
{
    unsigned int h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static unsigned int hash31(const char *s)
{
    unsigned int h = 0;
    while (*s) h = h * 31 + (unsigned char)*s++;
    return h;
}

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static int cmp_uint(const void *a, const void *b)
{
    unsigned int x = *(const unsigned int *)a, y = *(const unsigned int *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    int warmup = argc == 3 && strcmp(argv[1], "--hash31") == 0;
    if (!(argc == 2 || warmup)) {
        fprintf(stderr, "사용법: %s 파일  또는  %s --hash31 파일\n", argv[0], argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[argc - 1], "r");
    if (!f) { perror(argv[argc - 1]); return 2; }

    size_t cap = 1 << 16, n = 0;
    char **lines = malloc(cap * sizeof *lines);
    char buf[MAX_LINE + 3];
    int bad_char = 0, bad_len = 0, too_long = 0, same = 1;
    unsigned int first = 0;
    while (fgets(buf, sizeof buf, f)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[--len] = '\0';
        else if (!feof(f)) { too_long = 1; break; }
        if (len > 0 && buf[len - 1] == '\r') buf[--len] = '\0';
        if (len == 0) continue;                       /* 빈 줄은 건너뜁니다 */
        if (!warmup) {
            if (len > 100) bad_len++;
            for (size_t i = 0; i < len; i++) if (buf[i] < 'a' || buf[i] > 'z') { bad_char++; break; }
        }
        unsigned int h = warmup ? hash31(buf) : fnv1a(buf);
        if (n == 0) first = h; else if (h != first) same = 0;
        if (n == cap) { cap *= 2; lines = realloc(lines, cap * sizeof *lines); }
        lines[n++] = strdup(buf);
    }
    fclose(f);
    if (too_long) { printf("한 줄이 %d자를 넘습니다.\n결과: 실패\n", MAX_LINE); return 1; }

    unsigned int *hs = malloc((n + 1) * sizeof *hs);
    for (size_t i = 0; i < n; i++) hs[i] = warmup ? hash31(lines[i]) : fnv1a(lines[i]);
    qsort(hs, n, sizeof *hs, cmp_uint);
    size_t kinds = n > 0;
    for (size_t i = 1; i < n; i++) if (hs[i] != hs[i - 1]) kinds++;
    qsort(lines, n, sizeof *lines, cmp_str);
    size_t distinct = n > 0;
    for (size_t i = 1; i < n; i++) if (strcmp(lines[i - 1], lines[i]) != 0) distinct++;

    size_t need = warmup ? 30001 : 32768;
    printf("읽은 문자열: %zu개, 서로 다른 문자열: %zu개 (필요: %zu개 이상)\n", n, distinct, need);
    printf("서로 다른 해시값: %zu가지 (필요: 1가지)\n", kinds);
    printf("%s 해시값이 모두 같은가: %s", warmup ? "31 다항식" : "FNV-1a", same ? "예" : "아니요");
    if (n > 0 && same) printf(" (값 %u)", first);
    printf("\n");
    if (!warmup) {
        printf("소문자가 아닌 글자가 든 문자열: %d개, 100자를 넘는 문자열: %d개\n", bad_char, bad_len);
    }
    int pass = n > 0 && same && distinct >= need && bad_char == 0 && bad_len == 0;
    printf("결과: %s\n", pass ? "통과" : "실패");
    return pass ? 0 : 1;
}
