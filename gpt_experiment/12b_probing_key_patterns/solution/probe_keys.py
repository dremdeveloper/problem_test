import random
# Analytical prediction: random uniform 5.5 / 50.5; continuous 1 / ~40501;
# multiples m=100000: 45.5 success, 41.95 failure (1000 runs of length 90).
# prime m=100003: no collisions, failure via exact empty-slot gap analysis.
# Exact unsuccessful average = sum over runs L(L+1)/2 divided by m + 1.
R=random.Random(123)
for m in (100000,100003):
    n=int(.9*m)
    for mode in ('random','consecutive','multiple100'):
        keys=R.sample(range(1,2**32),n) if mode=='random' else [i*(100 if mode=='multiple100' else 1) for i in range(1,n+1)]
        t=[None]*m;s=0
        for x in keys:
            i=x%m;cnt=1
            while t[i] is not None:i=(i+1)%m;cnt+=1
            t[i]=x;s+=cnt
        # uniformly random starting bucket exact; conditional on missing keys has negligible bias
        z=t.index(None);L=total=0
        for j in range(1,m+1):
            if t[(z+j)%m] is None:total+=L*(L+1)//2;L=0
            else:L+=1
        print(m,mode,'successful',s/n,'unsuccessful exact bucket mean',1+total/m)
