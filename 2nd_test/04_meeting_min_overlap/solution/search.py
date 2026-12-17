# 문제 04 2차 풀이: 본문 규칙 1~4단계를 그대로 구현하고, 예제와 몸풀기를 확인한다.
# 구간이 모두 서로 다른 반례도 무작위 탐색으로 직접 찾는다.
import random, sys, itertools
from functools import lru_cache
def analyse(M, closed=False):
    n=len(M); ov=lambda a,b: (a[0]<=b[1] and b[0]<=a[1]) if closed else (a[0]<b[1] and b[0]<a[1])
    N=[sum(1<<j for j in range(n) if j!=i and ov(M[i],M[j])) for i in range(n)]
    @lru_cache(None)
    def g(S):
        if not S: return (0,0)
        c=[(bin(N[i]&S).count('1'),i) for i in range(n) if S>>i&1]; m=min(c)[0]
        r=[g(S&~(N[i]|1<<i)) for k,i in c if k==m]
        return 1+min(x[0] for x in r),1+max(x[1] for x in r)
    @lru_cache(None)
    def o(S):
        if not S: return 0
        i=S.bit_length()-1
        return max(o(S&~(1<<i)),1+o(S&~(N[i]|1<<i)))
    F=(1<<n)-1
    c=[(bin(N[i]).count('1'),i) for i in range(n)];m=min(c)[0]
    return o(F),g(F),[M[i] for k,i in c if k==m]
def once(M):   # 처음 한 번만 세는 규칙: 모든 동률 순서(작은 예제 전용)
    n=len(M);ov=lambda a,b:a[0]<b[1] and b[0]<a[1]
    d=[sum(ov(M[i],M[j]) for j in range(n) if j!=i) for i in range(n)]
    groups=[[i for i in range(n) if d[i]==k] for k in sorted(set(d))]
    res=set()
    def go(k,ch):
        if k==len(groups): res.add(len(ch));return
        for p in itertools.permutations(groups[k]):
            c=list(ch)
            for i in p:
                if all(not ov(M[i],M[j]) for j in c): c.append(i)
            go(k+1,c)
    go(0,[]);return min(res),max(res)
A=[(0,2),(3,5),(6,8),(9,11)]+[(1,4)]*3+[(4,7)]+[(7,10)]*3
B=[(0,20),(30,50),(60,80),(90,110),(10,40),(11,39),(12,38),(40,70),(70,100),(71,101),(72,102)]
C9=[(0,3),(1,5),(2,6),(4,8),(7,10),(9,13),(11,15),(12,16),(14,17)]
for name,M in (('정답 11개',A),('서로 다른 11개',B),('한 번만 세는 9개',C9)):
    print(name,'최적,(최소,최대),첫 선택 후보 =',analyse(M),'닫힌 구간 =',analyse(M,True)[:2])
print('9개 예제, 처음 한 번만 세는 규칙:',once(C9))
def rule(M,key):
    r=[]
    for m in sorted(M,key=key):
        if all(not(m[0]<x[1] and x[0]<m[1]) for x in r): r.append(m)
    return len(r)
print('몸풀기: 짧은 회의 먼저',rule([(0,4),(3,6),(5,9)],lambda m:m[1]-m[0]),'최적',analyse([(0,4),(3,6),(5,9)])[0],
      '/ 일찍 시작 먼저',rule([(0,10),(1,2),(3,4)],lambda m:m[0]),'최적',analyse([(0,10),(1,2),(3,4)])[0])
# 무작위로는 얼마나 드문가
random.seed(20261217);T=int(sys.argv[1]) if len(sys.argv)>1 else 100000;hit=0;one=0
for _ in range(T):
    M=[]
    while len(M)<12:
        s=random.randrange(0,24);M.append((s,s+random.randrange(1,9)))
    o,(lo,hi),_x=analyse(M);hit+=hi<o;one+=lo<o
print('무작위 12개 회의 %d벌: 모든 동률에서 실패 %d벌, 어떤 동률에서만 실패 %d벌'%(T,hit,one-hit))
