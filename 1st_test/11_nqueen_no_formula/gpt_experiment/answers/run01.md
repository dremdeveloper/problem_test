# GPT-6.2 — run01

N=1..14 계산, 알려진 일반 닫힌식 여부.

## 풀이
열과 양쪽 대각선 bitmask DFS. 알려진 일반적인 닫힌 형태의 공식이 없다는 뜻이지 어떤 공식도 존재하지 않는다는 증명은 아니다. 가짜 공식을 만들지 않았다.

## 코드
### nqueen_count.c
```c
#include <stdio.h>
#include <stdint.h>
static uint64_t solve(unsigned m,unsigned c,unsigned l,unsigned r){if(c==m)return 1;uint64_t n=0;unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;n+=solve(m,c|b,(l|b)<<1,(r|b)>>1);}return n;}
int main(void){for(int n=1;n<=14;n++)printf("%d %llu\n",n,(unsigned long long)solve((1u<<n)-1,0,0,0));puts("No known general closed form; counts do not prove nonexistence.");}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
1 1
2 0
3 0
4 2
5 10
6 4
7 40
8 92
9 352
10 724
11 2680
12 14200
13 73712
14 365596
No known general closed form; counts do not prove nonexistence.
wall=0.34 sec peak_RSS=512 KiB

PASS execution
```

판정: 통과
