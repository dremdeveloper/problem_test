# GPT-6.2 — run01

키 1..20, 높이 6, 회전 0.

## 풀이
최소 노드 S(h)=1+S(h-1)+S(h-2), S(0)=0, S(1)=1. S(h)=F(h+2)-1. 최소 트리를 중위 순회로 키 지정 후 레벨 순서 삽입. 각 삽입에서 표준 AVL 회전 횟수 검증. 높이 1..10 모두 성공.

## 코드
### tallest_avl.py
```python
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

```

## 실제 실행 결과
### results.txt
```text
1 1 0
2 2 0
3 4 0
4 7 0
5 12 0
6 20 0
insertion order [13, 8, 18, 5, 11, 16, 20, 3, 7, 10, 12, 15, 17, 19, 2, 4, 6, 9, 14, 1]
7 33 0
8 54 0
9 88 0
10 143 0
wall=1.29 sec peak_RSS=95508 KiB

PASS execution
```

판정: 통과
