# GPT-6.2 — run01

최대 50종, 단위 ≤10^9, 최소 반례를 1초 이내 찾기.

## 풀이
Pearson 후보: 내림차순 c에서 c[i-1]-1의 그리디 표현 g를 구하고 j≥i에 대해 g[j]를 1 증가, 뒤는 0. 후보의 그리디 개수가 표현 개수보다 크면 반례. O(n³). 작은 체계 9401개 DP 대조. 7,5,1의 최소 반례는 11이 아닌 10.

## 코드
### coin_answer.c
```c

#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <time.h>
static int64_t greedy(const int64_t*c,int n,int64_t x,int64_t*g){int64_t count=0;for(int i=0;i<n;i++){int64_t q=x/c[i];if(g)g[i]=q;count+=q;x%=c[i];}return count;}
static int64_t smallest(const int64_t*c,int n){int64_t best=-1,g[50];for(int i=1;i<n;i++){greedy(c,n,c[i-1]-1,g);for(int j=i;j<n;j++){int64_t x=c[j],k=1;for(int p=0;p<=j;p++){x+=g[p]*c[p];k+=g[p];}if(greedy(c,n,x,0)>k&&(best<0||x<best))best=x;}}return best;}
int main(void){int64_t c[]={999999997,999999937,500000003,7,1},w[]={7,5,1};clock_t t=clock();int64_t x=smallest(c,5);printf("large %lld time %.8f\n",(long long)x,(double)(clock()-t)/CLOCKS_PER_SEC);assert(x==1000000006&&smallest(w,3)==10);}

```

### coin_check.py
```python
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

```

## 실제 실행 결과
### c_results.txt
```text
large 1000000006 time 0.00000100
```

### results.txt
```text
warmup 10
large 1000000006 seconds 0.0002130430000022443
cross-check systems 9401
wall=2.11 sec peak_RSS=95512 KiB

PASS execution
```

판정: 통과
