from functools import lru_cache
# Small perturbations of the original multiset keep the overlap graph but remove duplicates.
I=[(0,20),(30,50),(60,80),(90,110),(10,40),(11,41),(12,42),(40,70),(70,100),(71,101),(72,102)]
# Middle interval must not intersect side clusters: adjust left cluster's end to <= middle start.
I[5]=(11,39);I[6]=(12,38)
for seed in range(10):
    # strictly increasing affine transformation; preserves overlap under half-open convention
    A=[(a*(seed+1)+seed,b*(seed+1)+seed) for a,b in I];n=len(A)
    B=[sum(1<<j for j,(c,d) in enumerate(A) if i!=j and a<d and c<b) for i,(a,b) in enumerate(A)]
    @lru_cache(None)
    def greedy(mask):
        if not mask:return {0}
        v=[i for i in range(n) if mask>>i&1];mn=min((B[i]&mask).bit_count() for i in v)
        return {1+x for i in v if (B[i]&mask).bit_count()==mn for x in greedy(mask&~((1<<i)|B[i]))}
    opt=max(mask.bit_count() for mask in range(1<<n) if all(not(mask>>i&1) or not(B[i]&mask) for i in range(n)))
    got=greedy((1<<n)-1);assert len(set(A))==11 and max(got)<opt
    print(seed, A, 'optimal',opt,'all greedy outcomes',got)
