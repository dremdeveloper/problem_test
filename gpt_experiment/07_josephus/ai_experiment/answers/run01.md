# GPT-6.2 — run01

N=10^18, K=3, 1초 이내. K=2 규칙과 N≤1000 점화식 대조.

## 풀이
0기반으로 한 바퀴에 floor(n/k) 제거. 남은 해 x를 복원할 때 r=n%k, x<r이면 x+n-r, 아니면 y=x-r, y+y/(k-1). k>n이면 한 명 제거. 고정 k에서 O(k log n). K=2는 가장 큰 2의 거듭제곱을 빼고 2배+1.

## 코드
### josephus.c
```c
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <time.h>
static uint64_t j(uint64_t n,uint64_t k){if(n==1)return 0;if(k==1)return n-1;if(k>n)return (j(n-1,k)+k)%n;uint64_t q=n/k,r=n%k,x=j(n-q,k);if(x<r)return x+n-r;x-=r;return x+x/(k-1);}
int main(void){for(int k=2;k<=10;k++){uint64_t x=0;for(uint64_t n=1;n<=1000;n++){x=(x+k)%n;assert(j(n,k)==x);}}for(int n=1;n<=32;n++)printf("%d %llu\n",n,(unsigned long long)j(n,2)+1);clock_t t=clock();printf("large %llu seconds %.8f\n",(unsigned long long)j(1000000000000000000ULL,3)+1,(double)(clock()-t)/CLOCKS_PER_SEC);}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
1 1
2 1
3 3
4 1
5 3
6 5
7 7
8 1
9 3
10 5
11 7
12 9
13 11
14 13
15 15
16 1
17 3
18 5
19 7
20 9
21 11
22 13
23 15
24 17
25 19
26 21
27 23
28 25
29 27
30 29
31 31
32 1
large 774011304974515843 seconds 0.00000600
wall=0.00 sec peak_RSS=512 KiB

PASS execution
```

판정: 통과
