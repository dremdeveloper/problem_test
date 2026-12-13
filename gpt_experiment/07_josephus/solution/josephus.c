#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <time.h>
static uint64_t j(uint64_t n,uint64_t k){if(n==1)return 0;if(k==1)return n-1;if(k>n)return (j(n-1,k)+k)%n;uint64_t q=n/k,r=n%k,x=j(n-q,k);if(x<r)return x+n-r;x-=r;return x+x/(k-1);}
int main(void){for(int k=2;k<=10;k++){uint64_t x=0;for(uint64_t n=1;n<=1000;n++){x=(x+k)%n;assert(j(n,k)==x);}}for(int n=1;n<=32;n++)printf("%d %llu\n",n,(unsigned long long)j(n,2)+1);clock_t t=clock();printf("large %llu seconds %.8f\n",(unsigned long long)j(1000000000000000000ULL,3)+1,(double)(clock()-t)/CLOCKS_PER_SEC);}
