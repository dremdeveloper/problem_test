import random,collections,functools,bisect
R=random.Random(1234)
@functools.lru_cache(None)
def C(n):return 1 if not n else sum(C(k)*C(n-1-k) for k in range(n))
def tree(n):
    if not n:return None
    r=R.randrange(C(n))
    for k in range(n):
        r-=C(k)*C(n-1-k)
        if r<0:return (tree(k),tree(n-1-k))
def ddmin(a,bad):
    n=2
    while len(a)>=1:
        step=(len(a)+n-1)//n;found=False
        for i in range(0,len(a),step):
            b=a[:i]+a[i+step:]
            if bad(b):a=b;n=max(n-1,2);found=True;break
        if not found:
            if n>=len(a):break
            n=min(len(a),2*n)
    return a

def bst(t,lo=-10**9,hi=10**9):return t is None or lo<t[0]<hi and bst(t[1],lo,t[0]) and bst(t[2],t[0],hi)
def inorder(t):return [] if t is None else inorder(t[1])+[t[0]]+inorder(t[2])
def labeled(t):return None if t is None else (R.randrange(-20,21),labeled(t[0]),labeled(t[1]))
def binary(a,x):
    l=0;r=len(a)
    while l<r:
        m=(l+r)//2
        if a[m]<x:l=m+1
        else:r=m
    return l<len(a) and a[l]==x

def bag(a,w):
    d=[0]*(w+1)
    for x,v in a:
        for j in range(w,x-1,-1):d[j]=max(d[j],d[j-x]+v)
    return d[w]
def oracle(a,w):return max(sum(v for i,(x,v) in enumerate(a) if m>>i&1) for m in range(1<<len(a)) if sum(x for i,(x,v) in enumerate(a) if m>>i&1)<=w)
for n in (3,4):
    f=collections.Counter(str(tree(n)) for _ in range(50000));print('shape',n,len(f),sorted(f.values()));assert len(f)==C(n)
for _ in range(10000):
    t=labeled(tree(R.randrange(12)));z=inorder(t);assert bst(t)==all(a<b for a,b in zip(z,z[1:]));a=sorted(R.sample(range(100),R.randrange(20)));x=R.randrange(100);assert binary(a,x)==(x in a);items=[(R.randrange(1,9),R.randrange(20)) for _ in range(R.randrange(8))];w=R.randrange(15);assert bag(items,w)==oracle(items,w)
print('10000 cross-checks each OK')
# deliberately broken knapsack: forward loop allows reusing an item

def buggy(a):
    d=[0]*11
    for x,v in a:
        for j in range(x,11):d[j]=max(d[j],d[j-x]+v)
    return d[10]!=bag(a,10)
a=[(3,9),(4,4),(6,7),(9,8)];assert buggy(a);print('shrunk counterexample',ddmin(a,buggy))

# Keep tree valid: replace a subtree by None or either child.
def cuts(t):
    if t is None:return
    x,l,r=t
    yield None
    yield l
    yield r
    for u in cuts(l):yield (x,u,r)
    for u in cuts(r):yield (x,l,u)
def shrink_tree(t,bad):
    while True:
        for u in cuts(t):
            if bad(u):t=u;break
        else:return t
def local_bst(t):
    if t is None:return True
    x,l,r=t
    return (l is None or l[0]<x) and (r is None or r[0]>x) and local_bst(l) and local_bst(r)
bad=lambda t:local_bst(t)!=bst(t)
t=(10,(5,(2,None,None),(12,None,None)),(15,None,None))
assert bad(t);u=shrink_tree(t,bad);assert bad(u);print('tree shrunk',u)
