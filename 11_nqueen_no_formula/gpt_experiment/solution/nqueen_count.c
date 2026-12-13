#include <stdio.h>
#include <stdint.h>
static uint64_t solve(unsigned m,unsigned c,unsigned l,unsigned r){if(c==m)return 1;uint64_t n=0;unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;n+=solve(m,c|b,(l|b)<<1,(r|b)>>1);}return n;}
int main(void){for(int n=1;n<=14;n++)printf("%d %llu\n",n,(unsigned long long)solve((1u<<n)-1,0,0,0));puts("No known general closed form; counts do not prove nonexistence.");}
