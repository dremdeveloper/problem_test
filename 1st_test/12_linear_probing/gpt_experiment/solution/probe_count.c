#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>
#define M 100003
static uint32_t table[M],seed=42;static int chain[M];
static uint32_t rng(void){seed^=seed<<13;seed^=seed>>17;return seed^=seed<<5;}
int main(void){double al[]={.5,.7,.9,.95};for(int k=0;k<4;k++){long long s=0,c=0,n=0;int limit=(int)(M*al[k]);for(int i=0;i<M;i++)table[i]=chain[i]=0;while(n<limit){uint32_t x=rng();int p=x%M,q=p,hits=1;while(table[q]&&table[q]!=x){q=(q+1)%M;hits++;}if(table[q])continue;table[q]=x;s+=hits;c+=++chain[p];n++;}double f=(1+1/(1-al[k]))/2;printf("%.2f linear %.6f formula %.6f chaining %.6f error %.6f\n",al[k],(double)s/n,f,(double)c/n,fabs((double)s/n-f));if(k<2)assert(fabs((double)s/n-f)<.05);}}
