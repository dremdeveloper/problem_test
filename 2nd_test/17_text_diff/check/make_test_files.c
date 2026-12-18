/*
 * 문제 17: 10만 줄짜리 시험 파일 두 개 만들기
 * - 옛 파일: 줄마다 무작위 내용(가끔 같은 줄이 되풀이되도록 일부는 짧은 어휘에서 고름)
 * - 새 파일: 옛 파일을 고르게 흩어진 위치에서 지우고, 바꾸고, 끼워 넣어 만듦
 *   (앞뒤 잘라 내기로는 범위가 거의 줄지 않게 첫 줄과 마지막 줄 근처도 바꿈)
 * - 31을 곱하는 해시에서 값이 같은 "...Aa"와 "...BB"를 일부러 한 쌍 넣음:
 *   옛 파일의 한 줄 "collision Aa"를 새 파일에서 "collision BB"로 바꿈
 * 사용법: ./make_test_files 줄수 고칠횟수 옛파일 새파일
 */
#include <stdio.h>
#include <stdlib.h>

static unsigned long long rng_state = 2024;
static unsigned int next_random(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (unsigned int)(rng_state >> 16);
}

static void random_line(char *buf)
{
    if (next_random() % 10 == 0)            /* 10%는 자주 나오는 줄 */
        sprintf(buf, "    return %u;", next_random() % 20);
    else
        sprintf(buf, "row %u: value=%u name=n%u", next_random(), next_random(), next_random() % 100000);
}

int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "사용법: %s 줄수 고칠횟수 옛파일 새파일\n", argv[0]); return 1; }
    int n = atoi(argv[1]), edits = atoi(argv[2]);
    FILE *fa = fopen(argv[3], "wb"), *fb = fopen(argv[4], "wb");
    int gap = n / (edits + 1);
    char line[128];
    int collision_at = n / 2;
    for (int i = 0; i < n; i++) {
        if (i == collision_at) {
            fprintf(fa, "collision Aa\n");
            fprintf(fb, "collision BB\n");
            continue;
        }
        random_line(line);
        int edit_here = (i % gap == 0) || i == 0 || i == n - 1;
        if (!edit_here) { fprintf(fa, "%s\n", line); fprintf(fb, "%s\n", line); continue; }
        switch (next_random() % 3) {
        case 0: fprintf(fa, "%s\n", line); break;                          /* 새 파일에서 지움 */
        case 1: fprintf(fa, "%s\n", line); random_line(line); fprintf(fb, "%s\n", line); break; /* 바꿈 */
        case 2: fprintf(fa, "%s\n", line); fprintf(fb, "%s\n", line);      /* 끼워 넣음 */
                random_line(line); fprintf(fb, "%s\n", line); break;
        }
    }
    fclose(fa); fclose(fb);
    return 0;
}
