#include <stdio.h>
#include <assert.h>
static long long d[31][31];
int main(void){for(int k=1;k<=15;k++){for(int p=0;p<=30;p++)for(int h=0;h<=30;h++)d[p][h]=0;d[0][0]=1;for(int p=0;p<30;p++)for(int h=0;h<=k;h++){if(h<k&&(p+h)/2<15)d[p+1][h+1]+=d[p][h];if(h)d[p+1][h-1]+=d[p][h];}printf("%d %lld\n",k,d[30][0]);if(k==15)assert(d[30][0]==9694845);}}
