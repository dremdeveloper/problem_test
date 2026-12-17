
#include <stdio.h>
#include <assert.h>
static long long C[16];static int p[8],used[9];static long long cnt;
static void visit(int i,int n){if(i==n){int a[8],top=0,want=1;for(int j=0;j<n;j++){a[top++]=p[j];while(top&&a[top-1]==want){top--;want++;}}cnt+=!top;return;}for(int j=1;j<=n;j++)if(!used[j]){used[j]=1;p[i]=j;visit(i+1,n);used[j]=0;}}
int main(void){C[0]=1;for(int n=1;n<=15;n++)for(int k=0;k<n;k++)C[n]+=C[k]*C[n-1-k];for(int n=1;n<=8;n++){cnt=0;visit(0,n);assert(cnt==C[n]);printf("%d %lld\n",n,cnt);}printf("15 %lld\n",C[15]);assert(C[15]==9694845);}
