# 문제 10 2차 풀이: 최소 노드 AVL 트리를 그려 레벨 순서로 삽입 순서를 만들고, 매 단계의 균형을 직접 검사한다.
import sys
S=[0,1]
for h in range(2,11): S.append(1+S[-1]+S[-2])
def build(h,lo):           # 키 lo부터 쓰는 높이 h 최소 노드 트리(왼쪽이 더 높음)
    if h<=0: return None
    l=build(h-1,lo); k=lo+S[h-1]; return (k,l,build(h-2,k+1))
def level(t):
    q=[t];r=[]
    while q:
        x=q.pop(0)
        if x: r.append(x[0]);q+=[x[1],x[2]]
    return r
def pre(t): return [t[0]]+pre(t[1])+pre(t[2]) if t else []
class N:
    def __init__(s,k): s.k=k;s.l=s.r=None;s.h=1
H=lambda t:t.h if t else 0
rot=0
def up(t): t.h=1+max(H(t.l),H(t.r))
def rr(p):
    global rot;rot+=1;c=p.l;p.l=c.r;c.r=p;up(p);up(c);return c
def rl(p):
    global rot;rot+=1;c=p.r;p.r=c.l;c.l=p;up(p);up(c);return c
def ins(t,k):
    if not t: return N(k)
    if k<t.k: t.l=ins(t.l,k)
    else: t.r=ins(t.r,k)
    up(t);b=H(t.l)-H(t.r)
    if b>1:
        if k>t.l.k: t.l=rl(t.l)
        return rr(t)
    if b<-1:
        if k<t.r.k: t.r=rr(t.r)
        return rl(t)
    return t
def real(t):   # (다시 계산한 높이, 균형인가)
    if not t: return 0,True
    a,x=real(t.l);b,y=real(t.r);h=1+max(a,b);return h,x and y and abs(a-b)<=1 and h==t.h
def ino(t): return ino(t.l)+[t.k]+ino(t.r) if t else []
def run(seq):
    global rot;rot=0;t=None;first=0;ok=True;mid=0
    for i,k in enumerate(seq):
        t=ins(t,k);h,b=real(t);ok&=b and ino(t)==sorted(seq[:i+1])
        if rot and not first: first=i+1
    return rot,first,H(t),ok
print('S(0..10) =',S)
for h in range(1,11):
    q=level(build(h,1));r=run(q)
    assert r[0]==0 and r[2]==h and r[3] and len(q)==S[h]
print('높이 1~10 모두 레벨 순서로 회전 없이 만들어짐')
t=build(6,1);L=level(t);P=pre(t)
print('레벨 순서',*L);print('(회전, 첫 회전 위치, 높이, 매 단계 정상) =',run(L))
print('전위 순서',*P);print('(회전, 첫 회전 위치, 높이, 매 단계 정상) =',run(P))
open(sys.argv[1],'w').write(' '.join(map(str,L))+'\n') if len(sys.argv)>1 else None
