import random
from array import array
from statistics import mean, pstdev
# uint32 uniform including zero, distinct inserted keys; failure conditioned on key absent.
def stats(m,keys):
    n=len(keys); occupied=bytearray(m); used_res=array('I',[0])*m; hit=0
    for x in keys:
        start=x%m; used_res[start]+=1; p=start; probes=1
        while occupied[p]: p=(p+1)%m; probes+=1
        occupied[p]=1; hit+=probes
    z=occupied.index(0);run=0;weighted=0;unweighted=0
    q,r=divmod(2**32,m)
    for j in range(m-1,-1,-1):
        p=(z+j)%m; run=run+1 if occupied[p] else 0
        probes=run+1; unweighted+=probes
        weighted+=(q+(p<r)-used_res[p])*probes
    return hit/n,weighted/(2**32-n),unweighted/m
for m in (100000,100003):
    n=9*m//10
    for kind in ('random','consecutive','multiple100'):
        vals=[]
        for seed in range(1,11):
            if kind!='random' and seed!=1:break
            keys=random.Random(seed).sample(range(2**32),n) if kind=='random' else range(1,n+1) if kind=='consecutive' else range(100,100*(n+1),100)
            a,b,c=stats(m,keys);vals.append((a,b));print(m,kind,seed,f'{a:.8f}',f'{b:.8f}',f'uniform_bucket={c:.8f}')
        print('mean/std',m,kind,*[(round(mean(x),6),round(pstdev(x),6)) for x in zip(*vals)])
