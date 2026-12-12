/* 12장 방식 N-Queen 백트래킹의 재귀 호출 수와 해의 개수를 정확히 셉니다.
   비트마스크로 같은 가지치기를 해서 호출 수는 배열 방식과 똑같습니다. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static int n; static unsigned full; static long long calls, sols;
static void place(int row, unsigned cols, unsigned d1, unsigned d2){
    calls++;
    if(row==n){sols++;return;}
    unsigned avail=full&~(cols|d1|d2);
    while(avail){unsigned b=avail&-avail; avail-=b; place(row+1,cols|b,(d1|b)<<1,(d2|b)>>1);}
}
int main(int argc,char**argv){(void)argc;int lo=atoi(argv[1]),hi=atoi(argv[2]);
 for(n=lo;n<=hi;n++){full=(1u<<n)-1;calls=sols=0;clock_t s=clock();place(0,0,0,0);
 printf("%d %lld %lld %.2f\n",n,calls,sols,(double)(clock()-s)/CLOCKS_PER_SEC);fflush(stdout);}}
