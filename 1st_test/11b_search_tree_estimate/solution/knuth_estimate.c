/* 커누스(Knuth, 1975)의 무작위 경로 추정법으로 N-Queen 백트래킹의 재귀 호출 수를 추정합니다.
   경로 하나: 0행부터 놓을 수 있는 칸 수 c1을 세고 그중 하나를 무작위로 고르고, 다음 행에서 c2를 세고 ...
   추정값 = 1 + c1 + c1*c2 + c1*c2*c3 + ...  (놓을 칸이 없거나 N행을 다 놓으면 멈춤)
   경로 여러 개의 평균이 실제 호출 수의 기댓값과 같습니다. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static unsigned long long s=88172645463325252ULL;
static unsigned long long rnd(void){s^=s<<13;s^=s>>7;s^=s<<17;return s;}
static double probe(int n){
    unsigned full=(1u<<n)-1,cols=0,d1=0,d2=0; double prod=1,est=1;
    for(int row=0;row<n;row++){
        unsigned avail=full&~(cols|d1|d2); int c=__builtin_popcount(avail);
        if(c==0) break;
        prod*=c; est+=prod;
        int k=rnd()%c; unsigned b=avail; while(k--) b&=b-1; b&=-b;
        cols|=b; d1=(d1|b)<<1; d2=(d2|b)>>1;
    }
    return est;
}
int main(int argc,char**argv){
    int lo=atoi(argv[1]),hi=atoi(argv[2]); long P=atol(argv[3]); if(argc>4) s=strtoull(argv[4],0,10);
    for(int n=lo;n<=hi;n++){double sum=0,sq=0;for(long i=0;i<P;i++){double e=probe(n);sum+=e;sq+=e*e;}
      double m=sum/P,var=sq/P-m*m; printf("%d %.4g %.2f%%\n",n,m,100*sqrt(var/P)/m);}
}
