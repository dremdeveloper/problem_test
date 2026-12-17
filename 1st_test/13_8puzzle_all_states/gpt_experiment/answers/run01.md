# GPT-6.2 — run01

전 상태 BFS, 방문·거리·대기열 합 ≤1MB(GitHub의 엄격 조건).

## 풀이
Lehmer rank/unrank 9! 전체 역함수 검증, 거리 362880바이트. 대기열을 없애고 거리 d인 상태를 층별로 스캔해 d+1을 채운다. 이동은 숫자 순열의 역전수 홀짝성을 보존하므로 181440개만 도달. 최장 31.

## 코드
### rank_bfs.c
```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define S 362880
static unsigned char d[S];static int f[]={1,1,2,6,24,120,720,5040,40320,362880};
static int rank(const int*a){int r=0;for(int i=0;i<9;i++){int k=0;for(int j=i+1;j<9;j++)k+=a[j]<a[i];r+=k*f[8-i];}return r;}
static void unrank(int r,int*a){int u[9]={0,1,2,3,4,5,6,7,8};for(int i=0;i<9;i++){int k=r/f[8-i];r%=f[8-i];a[i]=u[k];for(int j=k;j<8-i;j++)u[j]=u[j+1];}}
int main(void){int a[9],goal[]={1,2,3,4,5,6,7,8,0},st=rank(goal),t=1,m=0,hist[40]={0};for(int i=0;i<S;i++){unrank(i,a);assert(rank(a)==i);}memset(d,255,sizeof d);d[st]=0;for(int layer=0;;layer++){int found=0;for(int u=0;u<S;u++){if(d[u]!=layer)continue;found=1;unrank(u,a);int z=0;while(a[z])z++;int dr[]={-1,1,0,0},dc[]={0,0,-1,1};hist[d[u]]++;if(d[u]>m)m=d[u];for(int k=0;k<4;k++){int r=z/3+dr[k],c=z%3+dc[k];if(r<0||r>2||c<0||c>2)continue;int j=r*3+c;a[z]=a[j];a[j]=0;int v=rank(a);a[j]=a[z];a[z]=0;if(d[v]==255){d[v]=d[u]+1;t++;}}}if(!found)break;}printf("states %d max %d distance bytes %zu\n",t,m,sizeof d);for(int i=0;i<=m;i++)printf("%d %d\n",i,hist[i]);for(int i=0;i<S;i++)if(d[i]==m){unrank(i,a);for(int j=0;j<9;j++)printf("%d%c",a[j],j==8?'\n':' ');}assert(t==181440&&m==31);}

```

## 실제 실행 결과
### results.txt
```text
states 181440 max 31 distance bytes 362880
0 1
1 2
2 4
3 8
4 16
5 20
6 39
7 62
8 116
9 152
10 286
11 396
12 748
13 1024
14 1893
15 2512
16 4485
17 5638
18 9529
19 10878
20 16993
21 17110
22 23952
23 20224
24 24047
25 15578
26 14560
27 6274
28 3910
29 760
30 221
31 2
6 4 7 8 5 0 3 2 1
8 6 7 2 5 4 3 0 1
wall=0.05 sec peak_RSS=896 KiB
exit=0
```

판정: 통과
