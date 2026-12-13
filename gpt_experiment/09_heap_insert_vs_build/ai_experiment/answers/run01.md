# GPT-6.2 — run01

무작위/오름차순 N=100만, 삽입/상향식 비교 횟수.

## 풀이
무작위 순열에서 삽입 키가 조상으로 여러 단계 올라갈 확률은 작아 평균 이동 횟수는 상수 규모. 오름차순은 삽입마다 깊이만큼 이동. 상향식 비교 상한은 각 노드 높이의 두 배를 합산하면 2N 미만.

## 코드
### heap_compare.c
```c
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define N 1000000
static int a[N+1],b[N+1];static long long ct;
static int gt(int x,int y){ct++;return x>y;}
static void sw(int*x,int*y){int t=*x;*x=*y;*y=t;}
static void down(int i,int n){for(;;){int j=i*2;if(j>n)return;if(j<n&&gt(b[j+1],b[j]))j++;if(!gt(b[j],b[i]))return;sw(b+i,b+j);i=j;}}
int main(void){srand(17);for(int k=0;k<2;k++){for(int i=1;i<=N;i++)a[i]=i;if(k==0)for(int i=N;i>1;i--)sw(a+i,a+1+rand()%i);ct=0;for(int i=1;i<=N;i++){b[i]=a[i];int j=i;while(j>1&&gt(b[j],b[j/2])){sw(b+j,b+j/2);j/=2;}}for(int i=2;i<=N;i++)assert(b[i/2]>=b[i]);printf("%s insert %lld %.6f\n",k?"ascending":"random",ct,(double)ct/N);for(int i=1;i<=N;i++)b[i]=a[i];ct=0;for(int i=N/2;i>=1;i--)down(i,N);for(int i=2;i<=N;i++)assert(b[i/2]>=b[i]);printf("%s build %lld %.6f\n",k?"ascending":"random",ct,(double)ct/N);assert(ct<2LL*N);}}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
random insert 2281575 2.281575
random build 1881314 1.881314
ascending insert 17951445 17.951445
ascending build 1999974 1.999974
wall=0.17 sec peak_RSS=8320 KiB

PASS execution
```

판정: 통과
