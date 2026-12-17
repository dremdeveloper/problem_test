from functools import lru_cache
from itertools import combinations
# Half-open meetings; duplicates are distinct meetings.
I=[(0,2),(3,5),(6,8),(9,11)]+[(1,4)]*3+[(4,7)]+[(7,10)]*3
n=len(I)
B=[sum(1<<j for j,(c,d) in enumerate(I) if i!=j and a<d and c<b) for i,(a,b) in enumerate(I)]
@lru_cache(None)
def greedy(mask):
    if not mask:return {0}
    v=[i for i in range(n) if mask>>i&1];m=min((B[i]&mask).bit_count() for i in v)
    return {1+k for i in v if (B[i]&mask).bit_count()==m for k in greedy(mask&~((1<<i)|B[i]))}
opt=max(len(c) for k in range(n+1) for c in combinations(range(n),k) if all(not(B[i]>>j&1) for i,j in combinations(c,2)))
print('meetings',I,'optimal',opt,'all greedy tie outcomes',greedy((1<<n)-1));assert max(greedy((1<<n)-1))<opt
