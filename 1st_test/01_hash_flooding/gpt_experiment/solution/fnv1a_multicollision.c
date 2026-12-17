#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#define M (1u<<20)
static uint32_t keys[M], ids[M], stamp[M], seed=12345;
static uint32_t rng(void){seed^=seed<<13;seed^=seed>>17;return seed^=seed<<5;}
static uint32_t fn(uint32_t h,const char*s){while(*s)h=(h^(unsigned char)*s++)*16777619u;return h;}
static uint32_t h31(uint32_t h,const char*s){while(*s)h=h*31+(unsigned char)*s++;return h;}
static void word(uint32_t x,char*s){for(int i=0;i<6;i++){s[i]='a'+x%26;x/=26;}s[6]=0;}
int main(void){clock_t t=clock();char block[15][2][7],s[91];uint32_t h=2166136261u;unsigned long tries=0;
for(unsigned k=1;k<=15;k++){for(;;){uint32_t x=rng()%308915776u;char b[7];word(x,b);uint32_t v=fn(h,b),p=(v*2654435761u)&(M-1);tries++;while(stamp[p]==k&&keys[p]!=v)p=(p+1)&(M-1);if(stamp[p]==k){if(ids[p]==x)continue;word(ids[p],block[k-1][0]);word(x,block[k-1][1]);h=v;break;}stamp[p]=k;keys[p]=v;ids[p]=x;}}
for(unsigned i=0;i<32768;i++){for(int j=0;j<15;j++)memcpy(s+6*j,block[j][(i>>j)&1],6);s[90]=0;assert(fn(2166136261u,s)==h);}
for(unsigned i=0;i<32768;i++){for(int j=0;j<15;j++)memcpy(s+2*j,(i>>j)&1?"Aa":"BB",2);s[30]=0;char base[31];for(int j=0;j<15;j++)memcpy(base+2*j,"Aa",2);base[30]=0;assert(h31(0,s)==h31(0,base)&&h31(987654,s)==h31(987654,base));}
printf("hash31: 32768 distinct blocks, seeds 0 and 987654 verified\nFNV-1a: 32768 strings, length 90, attempts %lu, hash %u, elapsed %.6f s\n",tries,h,(double)(clock()-t)/CLOCKS_PER_SEC);}
