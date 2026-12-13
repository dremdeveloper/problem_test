#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define S 362880
static unsigned char d[S];static int f[]={1,1,2,6,24,120,720,5040,40320,362880};
static int rank(const int*a){int r=0;for(int i=0;i<9;i++){int k=0;for(int j=i+1;j<9;j++)k+=a[j]<a[i];r+=k*f[8-i];}return r;}
static void unrank(int r,int*a){int u[9]={0,1,2,3,4,5,6,7,8};for(int i=0;i<9;i++){int k=r/f[8-i];r%=f[8-i];a[i]=u[k];for(int j=k;j<8-i;j++)u[j]=u[j+1];}}
int main(void){int a[9],goal[]={1,2,3,4,5,6,7,8,0},st=rank(goal),t=1,m=0,hist[40]={0};for(int i=0;i<S;i++){unrank(i,a);assert(rank(a)==i);}memset(d,255,sizeof d);d[st]=0;for(int layer=0;;layer++){int found=0;for(int u=0;u<S;u++){if(d[u]!=layer)continue;found=1;unrank(u,a);int z=0;while(a[z])z++;int dr[]={-1,1,0,0},dc[]={0,0,-1,1};hist[d[u]]++;if(d[u]>m)m=d[u];for(int k=0;k<4;k++){int r=z/3+dr[k],c=z%3+dc[k];if(r<0||r>2||c<0||c>2)continue;int j=r*3+c;a[z]=a[j];a[j]=0;int v=rank(a);a[j]=a[z];a[z]=0;if(d[v]==255){d[v]=d[u]+1;t++;}}}if(!found)break;}printf("states %d max %d distance bytes %zu\n",t,m,sizeof d);for(int i=0;i<=m;i++)printf("%d %d\n",i,hist[i]);for(int i=0;i<S;i++)if(d[i]==m){unrank(i,a);for(int j=0;j<9;j++)printf("%d%c",a[j],j==8?'\n':' ');}assert(t==181440&&m==31);}
