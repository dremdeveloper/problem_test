# GPT-6.2 — run01

주어진 N=8..14 호출·시간으로 N=17을 실행 전에 예측.

## 풀이
14→15,15→16,16→17의 증가율을 6.2,6.6,7.0으로 사전 설정한 단순 외삽. 이후 동일 탐색 트리를 방문하는 bitmask로 실제 호출 수 계측. 시간은 주어진 책의 for-loop 환경 추정치이고 bitmask CPU 실측과 직접 비교할 수 없다.

## 코드
### count_calls.c
```c
#include <stdio.h>
#include <stdint.h>
#include <time.h>
static uint64_t calls,solutions;
static void rec(unsigned m,unsigned c,unsigned l,unsigned r){calls++;if(c==m){solutions++;return;}unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;rec(m,c|b,(l|b)<<1,(r|b)>>1);}}
int main(void){/* prediction fixed before measurement: extrapolate growth ratios, 14->17 roughly 6.2, 6.6, 7.0 */printf("prediction calls %.0f time %.2f sec (book-loop calibration only)\n",27358553.*6.2*6.6*7,1.352*6.2*6.6*7);fflush(stdout);for(int n=14;n<=17;n++){calls=solutions=0;clock_t t=clock();rec((1u<<n)-1,0,0,0);printf("%d calls %llu solutions %llu bitmask cpu %.3f\n",n,(unsigned long long)calls,(unsigned long long)solutions,(double)(clock()-t)/CLOCKS_PER_SEC);fflush(stdout);}}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
prediction calls 7836583921 time 387.27 sec (book-loop calibration only)
14 calls 27358553 solutions 365596 bitmask cpu 0.154
15 calls 171129072 solutions 2279184 bitmask cpu 0.954
16 calls 1141190303 solutions 14772512 bitmask cpu 6.434
17 calls 8017021932 solutions 95815104 bitmask cpu 43.333
wall=53.04 sec peak_RSS=512 KiB

PASS execution
```

판정: 부분 통과 (호출수 검증, 원본 for-loop 시간 미실측)
