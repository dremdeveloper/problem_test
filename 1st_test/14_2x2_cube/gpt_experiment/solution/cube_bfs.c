#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define P 5040
#define O 729
#define S (P*O)
static uint16_t pm[P][3],om[O][3];static unsigned char dist[S];static int queue[S];
static const int cp[3][8]={{3,0,1,2,4,5,6,7},{4,1,2,0,7,5,6,3},{1,5,2,3,0,4,6,7}},co[3][8]={{0,0,0,0,0,0,0,0},{2,0,0,1,1,0,0,2},{1,2,0,0,2,1,0,0}};
static int ix[]={0,1,2,3,4,5,7},f[]={1,1,2,6,24,120,720,5040};
static int pr(int*a){int r=0;for(int i=0;i<7;i++){int k=0;for(int j=i+1;j<7;j++)k+=a[ix[j]]<a[ix[i]];r+=k*f[6-i];}return r;}
static void pu(int r,int*a){int u[]={0,1,2,3,4,5,7};a[6]=6;for(int i=0;i<7;i++){int k=r/f[6-i];r%=f[6-i];a[ix[i]]=u[k];for(int j=k;j<6-i;j++)u[j]=u[j+1];}}
static int orank(int*a){int r=0;for(int i=0;i<6;i++)r=3*r+a[ix[i]];return r;}
static void ou(int r,int*a){int sum=0;for(int i=5;i>=0;i--){sum+=(a[ix[i]]=r%3);r/=3;}a[7]=(3-sum%3)%3;a[6]=0;}
static void init(void){int a[8],b[8];for(int i=0;i<P;i++){pu(i,a);assert(pr(a)==i);for(int k=0;k<3;k++){for(int j=0;j<8;j++)b[j]=a[cp[k][j]];pm[i][k]=pr(b);}}for(int i=0;i<O;i++){ou(i,a);assert(orank(a)==i);for(int k=0;k<3;k++){for(int j=0;j<8;j++)b[j]=(a[cp[k][j]]+co[k][j])%3;om[i][k]=orank(b);}}for(int i=0;i<P;i++)for(int k=0;k<3;k++){int p=i;for(int j=0;j<4;j++)p=pm[p][k];assert(p==i);}for(int i=0;i<O;i++)for(int k=0;k<3;k++){int p=i;for(int j=0;j<4;j++)p=om[p][k];assert(p==i);}}
static void bfs(int htm){memset(dist,255,sizeof dist);int h=0,t=0,hist[30]={0},max=0;dist[0]=0;queue[t++]=0;while(h<t){int u=queue[h++];int p=u/O,o=u%O;int d=dist[u];hist[d]++;if(d>max)max=d;for(int k=0;k<3;k++){int a=p,b=o;for(int j=1;j<=3;j++){a=pm[a][k];b=om[b][k];if(j==2&&!htm)continue;int v=a*O+b;if(dist[v]==255){dist[v]=d+1;queue[t++]=v;}}}}printf("%s states %d max %d farthest %d distance bytes %zu queue bytes %zu\n",htm?"HTM":"QTM",t,max,hist[max],sizeof dist,sizeof queue);for(int i=0;i<=max;i++)printf("%d %d\n",i,hist[i]);assert(t==S&&max==(htm?11:14)&&hist[max]==(htm?2644:276));}
int main(void){init();bfs(1);bfs(0);}
