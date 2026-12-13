# GPT-6.2 — run01

N=15, 용량 K=1..15별 정렬 가능 순열 수.

## 풀이
높이 K 이하인 Dyck 경로를 DP로 센다. push/pop 기록으로 출력 순서가 정해져 입력 순열도 유일하게 복원된다. d[steps][height], push 수 (steps+height)/2≤15, pop은 height>0.

## 코드
### stack_capacity.c
```c
#include <stdio.h>
#include <assert.h>
static long long d[31][31];
int main(void){for(int k=1;k<=15;k++){for(int p=0;p<=30;p++)for(int h=0;h<=30;h++)d[p][h]=0;d[0][0]=1;for(int p=0;p<30;p++)for(int h=0;h<=k;h++){if(h<k&&(p+h)/2<15)d[p+1][h+1]+=d[p][h];if(h)d[p+1][h-1]+=d[p][h];}printf("%d %lld\n",k,d[30][0]);if(k==15)assert(d[30][0]==9694845);}}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
1 1
2 16384
3 514229
4 2391485
5 5057369
6 7319744
7 8704089
8 9358677
9 9603089
10 9675125
11 9691625
12 9694469
13 9694817
14 9694844
15 9694845
wall=0.00 sec peak_RSS=512 KiB

PASS execution
```

판정: 통과
