# 문제 06 2차 풀이: 실제로 정렬해 보기, 231 모양, 칸 수 K, N = 15 경로 세기
from itertools import permutations, combinations
def need(p):
    """정렬에 필요한 스택 칸 수. 정렬할 수 없으면 0"""
    s=[];nx=1;top=0
    for x in p:
        s.append(x);top=max(top,len(s))
        while s and s[-1]==nx: s.pop();nx+=1
    return 0 if s else top
def any_way(p):
    """미루기까지 포함한 모든 동작 순서를 다 해 봄(곧바로 꺼내도 손해가 없는지 확인)"""
    n=len(p);seen=set();st=[(0,(),1)]
    while st:
        i,s,nx=st.pop()
        if nx>n:return True
        if (i,s) in seen: continue
        seen.add((i,s))
        if i<n: st.append((i+1,s+(p[i],),nx))
        if s and s[-1]==nx: st.append((i,s[:-1],nx+1))
    return False
def has231(p): return any(p[k]<p[i]<p[j] for i,j,k in combinations(range(len(p)),3))
def paths(N,K):
    d=[1]+[0]*K
    for _ in range(2*N):
        d=[(d[h-1] if h else 0)+(d[h+1] if h<K else 0) for h in range(K+1)]
    return d[0]
cat=[1]
for n in range(1,16): cat.append(sum(cat[k]*cat[n-1-k] for k in range(n)))
print('점화식 C(1..15) =',cat[1:])
for N in range(1,9):
    ok=bad=0;by=[0]*(N+1);leftok=True
    for p in permutations(range(1,N+1)):
        k=need(p);ok+=k>0
        if k: by[k]+=1
        if (k>0)==has231(p): bad+=1
        if N<=6 and any_way(p)!=(k>0): bad+=1
        if k and sorted(p[:p.index(N)])!=list(range(1,p.index(N)+1)): leftok=False
    cum=[sum(by[:k+1]) for k in range(1,N+1)]
    print(f'N={N}: 정렬 가능 {ok}, 231 판정과 어긋남 {bad}, N 앞은 항상 1~k: {leftok}, K별 누적 {cum}, 경로 세기와 일치 {cum==[paths(N,k) for k in range(1,N+1)]}')
print('N=15, K=1..15:',[paths(15,k) for k in range(1,16)])
print('K=2:',[paths(n,2) for n in range(1,9)],'K=3:',[paths(n,3) for n in range(1,9)])
