from itertools import permutations
from fractions import Fraction as F

def sort(a,l,r):
    if l>=r:return 0
    p=a[r];i=l
    for j in range(l,r):
        if a[j]<p:a[i],a[j]=a[j],a[i];i+=1
    a[i],a[r]=a[r],a[i]
    return r-l+sort(a,l,i-1)+sort(a,i+1,r)
for n in range(1,9):
    s=c=0
    for a in permutations(range(n)):s+=sort(list(a),0,n-1);c+=1
    e=2*(n+1)*sum(F(1,k) for k in range(1,n+1))-4*n
    assert F(s,c)==e;print(n,F(s,c),e)
