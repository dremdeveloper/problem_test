#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>
#include <assert.h>
#include <omp.h>
typedef struct {uint64_t sol,visits;} Count;
static Count visit(unsigned m,unsigned c,unsigned l,unsigned r){Count a={c==m,1};unsigned p=m&~(c|l|r);while(p){unsigned b=p&-p;p-=b;Count z=visit(m,c|b,(l|b)<<1,(r|b)>>1);a.sol+=z.sol;a.visits+=z.visits;}return a;}
/* Split by first row, then second row. Count the actually visited states once. */
static Count symmetry(int n,int threads){unsigned m=(1u<<n)-1;uint64_t sol=0,visits=1;if(n==1)return (Count){1,2};
#pragma omp parallel for num_threads(threads) schedule(dynamic) reduction(+:sol,visits)
for(int i=0;i<(n+1)/2;i++){unsigned a=1u<<i,p=m&~(a|(a<<1)|(a>>1));uint64_t weight=n%2&&i==n/2?1:2;visits++;while(p){unsigned b=p&-p;p-=b;Count z=visit(m,a|b,((a<<1)|b)<<1,((a>>1)|b)>>1);sol+=weight*z.sol;visits+=z.visits;}}
return (Count){sol,visits};}
int main(void){for(int n=5;n<=14;n++){Count b=visit((1u<<n)-1,0,0,0),s=symmetry(n,1),p=symmetry(n,2);assert(b.sol==s.sol&&s.sol==p.sol&&s.visits==p.visits);assert(s.visits*100<=b.visits*65);printf("N=%d sol=%"PRIu64" baseline=%"PRIu64" symmetry=%"PRIu64" ratio=%.5f\n",n,b.sol,b.visits,s.visits,(double)s.visits/b.visits);}for(int rep=1;rep<=10;rep++){double t=omp_get_wtime();Count a=visit((1u<<14)-1,0,0,0);double base=omp_get_wtime()-t;t=omp_get_wtime();Count b=symmetry(14,1);double one=omp_get_wtime()-t;t=omp_get_wtime();Count c=symmetry(14,2);double two=omp_get_wtime()-t;assert(a.sol==b.sol&&b.sol==c.sol&&b.visits==c.visits);printf("timing N=14 rep=%d base=%.6f sym1=%.6f sym2=%.6f\n",rep,base,one,two);} }
