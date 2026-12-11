/* 문제 06 재구성안: 스택에 한 번에 K개까지만 들어갈 때 정렬할 수 있는 순열의 수
   1) N <= 10: 모든 순열을 실제 스택으로 정렬해 보며 셉니다(전수 조사).
      정렬 가능한 순열이라면 동작 순서가 하나로 정해집니다.
      스택 맨 위가 다음에 내보낼 수이면 꺼내고, 아니면 다음 입력을 넣습니다.
      그 과정에서 스택에 쌓인 가장 많은 원소 수가 그 순열에 필요한 용량입니다.
   2) 넣기를 위로 한 칸, 꺼내기를 아래로 한 칸으로 그리면 순열 하나가 산 모양 경로 하나가 됩니다.
      필요한 용량은 경로의 가장 높은 곳이므로, 높이가 K를 넘지 않는 경로 수를 동적 계획법으로 셉니다. */
#include <stdio.h>
#include <string.h>
#define MAXN 20
static int n, perm[MAXN], usedv[MAXN+1];
static long long cnt_need[MAXN+1];   /* cnt_need[h]: 필요한 용량이 정확히 h인 순열 수 */
static int need(void){ /* 정렬 불가면 -1 */
    int st[MAXN],top=0,next=1,maxh=0;
    for(int i=0;i<n;i++){ st[top++]=perm[i]; if(top>maxh) maxh=top;
        while(top&&st[top-1]==next){top--;next++;} }
    return top==0?maxh:-1;}
static void gen(int i){ if(i==n){int h=need(); if(h>=0) cnt_need[h]++; return;}
    for(int v=1;v<=n;v++) if(!usedv[v]){usedv[v]=1;perm[i]=v;gen(i+1);usedv[v]=0;}}
static long long paths(int N,int K){ /* 위로 N번, 아래로 N번, 높이 0..K */
    long long f[MAXN+2],g[MAXN+2]; memset(f,0,sizeof f); f[0]=1;
    for(int s=0;s<2*N;s++){ memset(g,0,sizeof g);
        for(int h=0;h<=K;h++){ if(!f[h]) continue; if(h+1<=K) g[h+1]+=f[h]; if(h>0) g[h-1]+=f[h]; }
        memcpy(f,g,sizeof f);} return f[0];}
int main(void){
    printf("[1] 전수 조사와 동적 계획법 대조 (N = 1 ~ 10)\n");
    int bad=0;
    for(n=1;n<=10;n++){ memset(cnt_need,0,sizeof cnt_need); gen(0);
        long long acc=0; for(int K=1;K<=n;K++){ acc+=cnt_need[K]; if(acc!=paths(n,K)){bad++; printf("  불일치 N=%d K=%d\n",n,K);} }
        printf("  N=%2d: 정렬 가능 %lld개, 용량별 누적이 동적 계획법과 %s\n",n,acc,bad?"다름":"같음"); }
    printf("\n[2] N = 15에서 용량 K별 정렬 가능한 순열 수\n");
    for(int K=1;K<=15;K++) printf("  K=%2d: %lld\n",K,paths(15,K));
    return 0;}
