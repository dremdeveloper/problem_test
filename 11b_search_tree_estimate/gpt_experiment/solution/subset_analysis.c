#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <inttypes.h>
#include <math.h>
/* Count every call including root and terminal success. Candidates i>last with s+i<=target. */
typedef struct {uint64_t calls,sol;} Count;
static Count memo[61][801]; static unsigned char seen[61][801];static int N,T;
static Count exact(int last,int s){if(seen[last][s])return memo[last][s];Count a={1,s==T};if(s<T && s+(last+1+N)*(N-last)/2>=T)for(int i=last+1;i<=N&&s+i<=T;i++){Count b=exact(i,s+i);a.calls+=b.calls;a.sol+=b.sol;}seen[last][s]=1;return memo[last][s]=a;}
static Count brute(int last,int s){Count a={1,s==T};if(s<T && s+(last+1+N)*(N-last)/2>=T)for(int i=last+1;i<=N&&s+i<=T;i++){Count b=brute(i,s+i);a.calls+=b.calls;a.sol+=b.sol;}return a;}
static void init(int n,int t){N=n;T=t;for(int i=0;i<=60;i++)for(int j=0;j<=800;j++)seen[i][j]=0;}
static uint64_t state;static uint64_t rng(void){uint64_t z=(state+=UINT64_C(0x9e3779b97f4a7c15));z=(z^(z>>30))*UINT64_C(0xbf58476d1ce4e5b9);z=(z^(z>>27))*UINT64_C(0x94d049bb133111eb);return z^(z>>31);}
static unsigned uniform(unsigned n){uint64_t b=(uint64_t)(-((uint64_t)n))%n,x;do{x=rng();}while(x<b);return x%n;}
static long double estimate(void){int last=0,s=0;long double p=1,total=1;while(s<T && s+(last+1+N)*(N-last)/2>=T){int hi=N<T-s?N:T-s,c=hi-last;if(c<=0)break;p*=c;total+=p;last+=1+uniform(c);s+=last;}return total;}
int main(void){int cases[][2]={{4,5},{10,20},{20,60},{25,100},{30,150},{30,200},{36,250},{40,300},{50,500},{60,800}};for(int k=0;k<10;k++){init(cases[k][0],cases[k][1]);Count a=exact(0,0);if(N<=20){Count b=brute(0,0);assert(a.calls==b.calls&&a.sol==b.sol);}printf("exact %d %d %"PRIu64" %"PRIu64"\n",N,T,a.calls,a.sol);}init(4,5);assert(exact(0,0).calls==9&&exact(0,0).sol==2);init(50,500);assert(exact(0,0).calls==93425834483684ULL);init(36,250);long double ref=exact(0,0).calls;for(int seed=1;seed<=10;seed++){state=seed;long double s=0;for(int i=1;i<=1000000;i++){s+=estimate();if(i==100000||i==1000000)printf("seed %d samples %d estimate %.0Lf percent %.3Lf\n",seed,i,s/i,100*s/i/ref);}}}
