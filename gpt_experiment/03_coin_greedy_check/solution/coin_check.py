from itertools import combinations
from time import perf_counter

def greedy(c,x):
    a=[]
    for v in c:q,x=divmod(x,v);a.append(q)
    return a

def pearson(c):
    c=sorted(set(c),reverse=True);assert c[-1]==1
    best=None
    for i in range(1,len(c)):
        g=greedy(c,c[i-1]-1)
        for j in range(i,len(c)):
            a=g[:j]+[g[j]+1]+[0]*(len(c)-j-1)
            x=sum(v*k for v,k in zip(c,a))
            if sum(greedy(c,x))>sum(a) and (best is None or x<best):best=x
    return best

def dp(c):
    c=sorted(c);limit=sum(c[-2:]);d=[0]+[10**9]*limit
    for x in range(1,limit+1):
        d[x]=min(d[x-v]+1 for v in c if v<=x)
        if d[x]<sum(greedy(c[::-1],x)):return x
    return None
if __name__=='__main__':
    t=perf_counter();print('warmup',pearson([1,5,7]));print('large',pearson([1,7,500000003,999999937,999999997]),'seconds',perf_counter()-t)
    n=0
    for k in range(1,6):
        for c in combinations(range(2,19),k):
            c=(1,)+c;assert pearson(c)==dp(c),c;n+=1
    print('cross-check systems',n)
