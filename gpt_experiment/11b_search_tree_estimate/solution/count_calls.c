#include <stdio.h>
#include <stdint.h>
#include <time.h>
static uint64_t calls,solutions;
static void rec(unsigned m,unsigned c,unsigned l,unsigned r){calls++;if(c==m){solutions++;return;}unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;rec(m,c|b,(l|b)<<1,(r|b)>>1);}}
int main(void){/* prediction fixed before measurement: extrapolate growth ratios, 14->17 roughly 6.2, 6.6, 7.0 */printf("prediction calls %.0f time %.2f sec (book-loop calibration only)\n",27358553.*6.2*6.6*7,1.352*6.2*6.6*7);fflush(stdout);for(int n=14;n<=17;n++){calls=solutions=0;clock_t t=clock();rec((1u<<n)-1,0,0,0);printf("%d calls %llu solutions %llu bitmask cpu %.3f\n",n,(unsigned long long)calls,(unsigned long long)solutions,(double)(clock()-t)/CLOCKS_PER_SEC);fflush(stdout);}}
