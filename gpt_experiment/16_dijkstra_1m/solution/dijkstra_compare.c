#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <limits.h>
#include <time.h>
#include <assert.h>
#define INF UINT64_MAX
#define MAX_N 1000000
#define MAX_E 4000000
static int head[MAX_N],to[MAX_E],next[MAX_E],wt[MAX_E],ec;
static uint64_t dist[MAX_N]; static int parent[MAX_N],path[MAX_N];static unsigned char done[MAX_N];
typedef struct{int v;uint64_t d;} Entry;
static Entry *heap;static size_t hn,cap;
static int less(Entry a,Entry b){return a.d<b.d||(a.d==b.d&&a.v<b.v);}
static void push(Entry x){if(hn==cap){cap=cap?2*cap:1024;Entry *p=realloc(heap,cap*sizeof *p);if(!p)exit(2);heap=p;}size_t i=hn++;while(i&&less(x,heap[(i-1)/2])){heap[i]=heap[(i-1)/2];i=(i-1)/2;}heap[i]=x;}
static Entry pop(void){Entry ans=heap[0],x=heap[--hn];if(!hn)return ans;size_t i=0;while(2*i+1<hn){size_t j=2*i+1;if(j+1<hn&&less(heap[j+1],heap[j]))j++;if(!less(heap[j],x))break;heap[i]=heap[j];i=j;}heap[i]=x;return ans;}
static uint32_t state;static uint32_t rng(void){state^=state<<13;state^=state>>17;return state^=state<<5;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void arc(int u,int v,int w){assert(ec<MAX_E);to[ec]=v;wt[ec]=w;next[ec]=head[u];head[u]=ec++;}
static void road(int u,int v){int w=1+rng()%100;arc(u,v,w);arc(v,u,w);}
static void build(int h,int w,uint32_t seed){state=seed;ec=0;for(int i=0;i<h*w;i++)head[i]=-1;for(int r=0;r<h;r++)for(int c=0;c<w;c++){int u=r*w+c;if(c+1<w)road(u,u+1);if(r+1<h)road(u,u+w);}}
typedef struct{uint64_t d,stale,settled;double sec;int complete;} Result;
static Result solve(int n,int src,int dst,int pq,double limit){for(int i=0;i<n;i++){dist[i]=INF;parent[i]=-1;done[i]=0;}hn=0;dist[src]=0;if(pq)push((Entry){src,0});Result r={INF,0,0,0,0};double t=now();for(;;){int u=-1;if(pq){while(hn){Entry e=pop();if(done[e.v]||e.d!=dist[e.v]){r.stale++;continue;}u=e.v;break;}}else{if(now()-t>limit)break;for(int i=0;i<n;i++)if(!done[i]&&dist[i]!=INF&&(u<0||dist[i]<dist[u]))u=i;}if(u<0){r.complete=1;break;}done[u]=1;r.settled++;if(u==dst){r.d=dist[u];r.complete=1;break;}for(int e=head[u];e!=-1;e=next[e]){int v=to[e];uint64_t nd=dist[u]+wt[e];if(nd<dist[v]){dist[v]=nd;parent[v]=u;if(pq)push((Entry){v,nd});}}}r.sec=now()-t;return r;}
static int verify_path(int n,int src,int dst,uint64_t expected,FILE *fp){/* Clipped labels form a lower-bound certificate on every edge. */
assert(dist[src]==0 && dist[dst]==expected);for(int u=0;u<n;u++){uint64_t pu=dist[u]<expected?dist[u]:expected;for(int e=head[u];e!=-1;e=next[e]){uint64_t pv=dist[to[e]]<expected?dist[to[e]]:expected;assert(pv<=pu+(unsigned)wt[e]);}}int len=0;for(int u=dst;u!=-1;u=parent[u]){assert(len<n);path[len++]=u;}assert(path[len-1]==src);uint64_t sum=0;for(int k=len-1;k>0;k--){int u=path[k],v=path[k-1],e=head[u];while(e!=-1&&to[e]!=v)e=next[e];assert(e!=-1);sum+=wt[e];}assert(sum==expected);if(fp)for(int k=len-1;k>=0;k--)fprintf(fp,"%d\n",path[k]);return len;}
int main(void){for(int seed=1;seed<=10;seed++){int h=20+seed,w=23+seed,n=h*w;build(h,w,seed);int src=seed,dst=n-1-seed;Result a=solve(n,src,dst,0,10),b=solve(n,src,dst,1,10);assert(a.complete&&b.complete&&a.d==b.d);printf("seed=%d n=%d distance=%"PRIu64" stale=%"PRIu64" certificate=OK path=%d\n",seed,n,b.d,b.stale,verify_path(n,src,dst,b.d,NULL));}int H[]={100,250,1000},W[]={100,400,1000};for(int k=0;k<3;k++){int n=H[k]*W[k];build(H[k],W[k],2026);Result a=solve(n,0,n-1,0,2),b=solve(n,0,n-1,1,2);assert(b.complete&&(!a.complete||a.d==b.d));char name[80];snprintf(name,sizeof name,"path_%d.txt",n);FILE*f=fopen(name,"w");assert(f);int len=verify_path(n,0,n-1,b.d,f);fclose(f);printf("n=%d array=%s %.6f heap=%"PRIu64" %.6f settled=%"PRIu64" stale=%"PRIu64" certificate=OK path=%d\n",n,a.complete?"complete":"timeout",a.sec,b.d,b.sec,b.settled,b.stale,len);}free(heap);}
