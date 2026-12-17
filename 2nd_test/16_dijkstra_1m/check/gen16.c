/*
 * 문제 16 표준 도시를 파일로 씁니다. 다른 언어로 엔진을 만들 때도 같은 도시를 쓸 수 있습니다.
 * 실행: ./gen16 > city16.txt          (한 변 1,000, 교차로 100만 개)
 *       ./gen16 100 > city_small.txt  (한 변을 바꿔서)
 *       ./gen16 1000 50 > city50.txt  (도로 시간을 50 ~ 100으로. A* 추가 실험용)
 * 형식: 첫 줄에 "한변 교차로수 도로수", 다음 줄부터 도로마다 "교차로a 교차로b 시간"(양방향)
 *       교차로 (r, c)의 번호는 r × 한변 + c입니다.
 */
#include <stdio.h>
#include "city16.h"

static void print_road(int a, int b, int w) { printf("%d %d %d\n", a, b, w); }

int main(int argc, char **argv)
{
    int side = argc > 1 ? atoi(argv[1]) : 1000;
    if (side < 2 || side > 2000) { fprintf(stderr, "한 변은 2 ~ 2000\n"); return 1; }
    int low = argc > 2 ? atoi(argv[2]) : 1;
    if (low < 1 || low > 100) { fprintf(stderr, "가장 짧은 도로 시간은 1 ~ 100\n"); return 1; }
    long long roads = 2LL * side * (side - 1);
    printf("%d %d %lld\n", side, side * side, roads);
    build_city(side, low, print_road);
    return 0;
}
