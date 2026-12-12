/* 선형 탐사에서 키 분포와 테이블 크기에 따라 성공·실패 탐색 평균 탐사 횟수가 어떻게 달라지는지 잽니다.
   해시는 key % m, 충돌하면 다음 칸으로. 탐사 횟수는 들여다본 칸 수(마지막 빈 칸 포함)입니다.
   성공 탐색: 넣은 키를 모두 찾을 때의 평균(넣을 때 센 칸 수와 같음)
   실패 탐색: 테이블에 없는 무작위 32비트 키 100만 개를 찾을 때의 평균 */
#include <stdio.h>
#include <stdlib.h>
static unsigned long long st;
static unsigned rnd(void){st^=st<<13;st^=st>>7;st^=st<<17;return (unsigned)(st>>32);}
static char *used; static unsigned *keyat;
static int run(int m,double alpha,int kind,unsigned long long seed,double*succ,double*fail){
  st=seed; for(int i=0;i<m;i++)used[i]=0;
  int n=(int)(alpha*m); long long p=0;
  for(int k=0;k<n;k++){
    unsigned key= kind==0? rnd() : kind==1? (unsigned)(k+1) : (unsigned)(k+1)*100u;
    int h=key%m,c=1; while(used[h]){h=h+1==m?0:h+1;c++;} used[h]=1;keyat[h]=key;p+=c;}
  *succ=(double)p/n;
  long long q=0; int T=1000000, done=0;
  while(done<T){unsigned key=rnd(); int h=key%m,c=1,found=0;
    while(used[h]){ if(keyat[h]==key){found=1;break;} h=h+1==m?0:h+1;c++;}
    if(found) continue;
    q+=c; done++;}
  *fail=(double)q/T; return 0;}
int main(void){
  used=malloc(200000);keyat=malloc(200000*4);
  const char*nm[3]={"무작위 32비트","1부터 연속","100의 배수"};
  int ms[2]={100000,100003}; double al[2]={0.5,0.9};
  for(int a=0;a<2;a++){double A=al[a];
    printf("α=%.1f 식: 성공 %.2f, 실패 %.2f\n",A,(1+1/(1-A))/2,(1+1/((1-A)*(1-A)))/2);
    for(int mi=0;mi<2;mi++)for(int k=0;k<3;k++){double s,f,ss=0,ff=0;int R=k==0?20:1;
      for(int r=0;r<R;r++){run(ms[mi],A,k,0x9E3779B97F4A7C15ULL^(r+1)*7919ULL,&s,&f);ss+=s;ff+=f;}
      printf("  m=%6d %-14s 성공 %10.2f  실패 %12.2f\n",ms[mi],nm[k],ss/R,ff/R);}}
}
