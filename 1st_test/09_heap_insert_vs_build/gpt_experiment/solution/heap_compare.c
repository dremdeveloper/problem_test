#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define N 1000000
static int a[N+1],b[N+1];static long long ct;
static int gt(int x,int y){ct++;return x>y;}
static void sw(int*x,int*y){int t=*x;*x=*y;*y=t;}
static void down(int i,int n){for(;;){int j=i*2;if(j>n)return;if(j<n&&gt(b[j+1],b[j]))j++;if(!gt(b[j],b[i]))return;sw(b+i,b+j);i=j;}}
int main(void){srand(17);for(int k=0;k<2;k++){for(int i=1;i<=N;i++)a[i]=i;if(k==0)for(int i=N;i>1;i--)sw(a+i,a+1+rand()%i);ct=0;for(int i=1;i<=N;i++){b[i]=a[i];int j=i;while(j>1&&gt(b[j],b[j/2])){sw(b+j,b+j/2);j/=2;}}for(int i=2;i<=N;i++)assert(b[i/2]>=b[i]);printf("%s insert %lld %.6f\n",k?"ascending":"random",ct,(double)ct/N);for(int i=1;i<=N;i++)b[i]=a[i];ct=0;for(int i=N/2;i>=1;i--)down(i,N);for(int i=2;i<=N;i++)assert(b[i/2]>=b[i]);printf("%s build %lld %.6f\n",k?"ascending":"random",ct,(double)ct/N);assert(ct<2LL*N);}}
