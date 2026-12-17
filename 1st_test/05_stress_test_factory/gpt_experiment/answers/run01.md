# GPT-6.2 — run01

동일 노드 수 모든 이진 트리 모양 균등, 배열/트리 반례 축소. BST·이진 탐색·0/1 배낭 검증.

## 풀이
카탈란 수 가중치 C(k)C(n-1-k)로 왼쪽 크기를 뽑고 양쪽 재귀. C 구현은 rejection sampling으로 모듈로 편향을 줄이고 N≤30 범위. 배열은 델타 디버깅, 트리는 서브트리 삭제 또는 자식 승격. Python 오라클로 세 알고리즘 10000회씩 대조.

## 코드
### factory.c
```c

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define MAX 30
typedef struct Node {int key;struct Node*l,*r;} Node;
static uint64_t C[MAX+1],state=88172645463325252ULL;
static uint64_t rand64(void){state^=state<<13;state^=state>>7;return state^=state<<17;}
static uint64_t uniform(uint64_t n){uint64_t threshold=(uint64_t)(-n)%n,r;do{r=rand64();}while(r<threshold);return r%n;}
static Node*node(int x,Node*l,Node*r){Node*t=malloc(sizeof *t);assert(t);*t=(Node){x,l,r};return t;}
static void release(Node*t){if(t){release(t->l);release(t->r);free(t);}}
static Node*clone(const Node*t){return t?node(t->key,clone(t->l),clone(t->r)):NULL;}
static Node*gen(int n){if(!n)return NULL;uint64_t x=uniform(C[n]);int k=0;for(;k<n;k++){uint64_t z=C[k]*C[n-1-k];if(x<z)break;x-=z;}return node((int)uniform(41)-20,gen(k),gen(n-1-k));}
static void bits(const Node*t,int*x){*x=(*x<<1)|(t!=NULL);if(t){bits(t->l,x);bits(t->r,x);}}
static int shape(const Node*t){int x=0;bits(t,&x);return x;}
static size_t ddmin(int*a,size_t n,int(*bad)(const int*,size_t)){int*b=malloc((n+1)*sizeof *b);assert(b);size_t g=2;while(n){size_t chunk=(n+g-1)/g;int found=0;for(size_t i=0;i<n;i+=chunk){size_t end=i+chunk<n?i+chunk:n,len=n-(end-i);memcpy(b,a,i*sizeof *b);memcpy(b+i,a+end,(n-end)*sizeof *b);if(bad(b,len)){memcpy(a,b,len*sizeof *a);n=len;g=g>2?g-1:2;found=1;break;}}if(!found){if(g>=n)break;g=2*g<n?2*g:n;}}free(b);return n;}
static int prune(Node**root,Node**p,int(*bad)(const Node*)){if(!*p)return 0;Node*old=*p;Node*choice[]={NULL,old->l,old->r};for(int i=0;i<3;i++){Node*rep=clone(choice[i]);*p=rep;if(bad(*root)){release(old);return 1;}release(rep);*p=old;}return prune(root,&old->l,bad)||prune(root,&old->r,bad);}
static Node*shrink(Node*t,int(*bad)(const Node*)){while(prune(&t,&t,bad));return t;}
static int bst(const Node*t,long lo,long hi){return !t||(lo<t->key&&t->key<hi&&bst(t->l,lo,t->key)&&bst(t->r,t->key,hi));}
static int local(const Node*t){return !t||((!t->l||t->l->key<t->key)&&(!t->r||t->r->key>t->key)&&local(t->l)&&local(t->r));}
static int badtree(const Node*t){return local(t)!=bst(t,-2147483649L,2147483648L);}
static int badarr(const int*a,size_t n){for(size_t i=0;i<n;i++)if(a[i]==42)return 1;return 0;}
static int size(const Node*t){return t?1+size(t->l)+size(t->r):0;}
int main(void){C[0]=1;for(int n=1;n<=MAX;n++)for(int k=0;k<n;k++)C[n]+=C[k]*C[n-1-k];for(int n=3;n<=4;n++){int ids[14],counts[14]={0},k=0;for(int i=0;i<50000;i++){Node*t=gen(n);int id=shape(t),j=0;for(;j<k;j++)if(ids[j]==id)break;if(j==k){assert(k<14);ids[k++]=id;}counts[j]++;release(t);}assert(k==(int)C[n]);printf("shapes %d:",n);for(int j=0;j<k;j++)printf(" %d",counts[j]);puts("");}int a[]={1,2,42,5,6};assert(ddmin(a,5,badarr)==1&&a[0]==42);Node*t=node(10,node(5,node(2,0,0),node(12,0,0)),node(15,0,0));assert(badtree(t));t=shrink(t,badtree);assert(badtree(t));printf("tree minimized nodes %d\n",size(t));release(t);puts("array minimized [42]");}

```

### stress_oracles.py
```python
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

```

## 실제 실행 결과
### c_results.txt
```text
shapes 3: 10036 10049 10042 9835 10038
shapes 4: 3432 3659 3596 3595 3671 3566 3568 3519 3517 3555 3630 3541 3589 3562
tree minimized nodes 3
array minimized [42]
```

### results.txt
```text
shape 3 5 [9946, 9952, 9995, 10052, 10055]
shape 4 14 [3484, 3512, 3537, 3542, 3547, 3549, 3554, 3562, 3578, 3596, 3602, 3641, 3645, 3651]
10000 cross-checks each OK
shrunk counterexample [(4, 4)]
tree shrunk (10, (5, None, (12, None, None)), None)
PASS execution
```

판정: 통과 (C와 Python 분리)
