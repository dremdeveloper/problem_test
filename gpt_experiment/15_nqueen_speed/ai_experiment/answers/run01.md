# GPT-6.2 — run01

N=17 동일 컴퓨터 기준 10배 이상, N=1..12 대조.

## 풀이
첫 행 반사 대칭, 두 행으로 세분화한 OpenMP 동적 스케줄링. 홀수 중앙 열은 가중치 1. 정답은 같지만 실측 5.802배로 10배 조건 실패. 이 환경 CPU quota 4코어이며, 두 N=17 실험이 일부 동시에 실행되어 엄밀한 독립 성능 비교가 아니다.

## 코드
### queens_speed.c
```c
#include <stdio.h>
#include <stdint.h>
#include <omp.h>
#include <assert.h>
static uint64_t rec(unsigned m,unsigned c,unsigned l,unsigned r){if(c==m)return 1;uint64_t n=0;unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;n+=rec(m,c|b,(l|b)<<1,(r|b)>>1);}return n;}
static uint64_t sym(int n){unsigned m=(1u<<n)-1;uint64_t s=0;/* first two rows split into tasks; first-row mirror weighting */
#pragma omp parallel for schedule(dynamic) reduction(+:s)
for(int x=0;x<(n+1)/2*n;x++){int i=x/n,j=x%n;unsigned a=1u<<i,b=1u<<j;if(b&(a|(a<<1)|(a>>1)))continue;s+=(i==n/2&&n%2?1:2)*rec(m,a|b,((a<<1)|b)<<1,((a>>1)|b)>>1);}return n==1?1:s;}
int main(void){for(int n=1;n<=12;n++)assert(rec((1u<<n)-1,0,0,0)==sym(n));int n=17;double t=omp_get_wtime();uint64_t a=rec((1u<<n)-1,0,0,0);double base=omp_get_wtime()-t;printf("base %llu %.6f sec\n",(unsigned long long)a,base);fflush(stdout);t=omp_get_wtime();uint64_t b=sym(n);double fast=omp_get_wtime()-t;printf("parallel %llu %.6f sec speedup %.3f threads %d\n",(unsigned long long)b,fast,base/fast,omp_get_max_threads());assert(a==b&&a==95815104);}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
base 95815104 44.159441 sec
parallel 95815104 7.610826 sec speedup 5.802 threads 4
wall=51.83 sec peak_RSS=768 KiB

PASS execution
```

판정: 실패 (속도 목표 미달)
