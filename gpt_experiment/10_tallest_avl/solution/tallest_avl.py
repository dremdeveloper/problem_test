from collections import deque
class Node:
    def __init__(self,x):self.x=x;self.l=self.r=None

def h(t):return 0 if t is None else 1+max(h(t.l),h(t.r))
def shape(k):
    if k<=0:return None
    t=Node(0);t.l=shape(k-1);t.r=shape(k-2);return t

def label(t,start=1):
    if t is None:return start
    t.x=label(t.l,start);return label(t.r,t.x+1)
def bfs(t):
    q=deque([t]);a=[]
    while q:
        x=q.popleft()
        if x:a.append(x.x);q.extend([x.l,x.r])
    return a
rot=0

def rotate(t,left):
    global rot;rot+=1
    if left:u=t.r;t.r=u.l;u.l=t
    else:u=t.l;t.l=u.r;u.r=t
    return u

def insert(t,x):
    if not t:return Node(x)
    if x<t.x:t.l=insert(t.l,x)
    else:t.r=insert(t.r,x)
    if h(t.l)-h(t.r)>1:
        if x>t.l.x:t.l=rotate(t.l,True)
        return rotate(t,False)
    if h(t.r)-h(t.l)>1:
        if x<t.r.x:t.r=rotate(t.r,False)
        return rotate(t,True)
    return t
for k in range(1,11):
    t=shape(k);label(t);a=bfs(t);s=None;rot=0
    for x in a:s=insert(s,x);assert rot==0
    assert h(s)==k;print(k,len(a),rot)
    if k==6:print('insertion order',a)
