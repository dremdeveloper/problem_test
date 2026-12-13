
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <time.h>
static int64_t greedy(const int64_t*c,int n,int64_t x,int64_t*g){int64_t count=0;for(int i=0;i<n;i++){int64_t q=x/c[i];if(g)g[i]=q;count+=q;x%=c[i];}return count;}
static int64_t smallest(const int64_t*c,int n){int64_t best=-1,g[50];for(int i=1;i<n;i++){greedy(c,n,c[i-1]-1,g);for(int j=i;j<n;j++){int64_t x=c[j],k=1;for(int p=0;p<=j;p++){x+=g[p]*c[p];k+=g[p];}if(greedy(c,n,x,0)>k&&(best<0||x<best))best=x;}}return best;}
int main(void){int64_t c[]={999999997,999999937,500000003,7,1},w[]={7,5,1};clock_t t=clock();int64_t x=smallest(c,5);printf("large %lld time %.8f\n",(long long)x,(double)(clock()-t)/CLOCKS_PER_SEC);assert(x==1000000006&&smallest(w,3)==10);}
