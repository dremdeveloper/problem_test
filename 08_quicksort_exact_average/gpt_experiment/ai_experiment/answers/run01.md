# GPT-6.2 — run01

Lomuto 비교 평균 정확한 분수, N=1..8 검증.

## 풀이
E_n=n-1+2/n·ΣE_k. n과 n-1의 식을 빼면 nE_n=(n+1)E_{n-1}+2(n-1), 풀면 2(n+1)H_n-4n. 각 피벗 비교와 BST 조상-자손 쌍이 대응. 정확한 Fraction으로 검증.

## 코드
### exact_average.py
```python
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

```

## 실제 실행 결과
### results.txt
```text
1 0 0
2 1 1
3 8/3 8/3
4 29/6 29/6
5 37/5 37/5
6 103/10 103/10
7 472/35 472/35
8 2369/140 2369/140
wall=1.51 sec peak_RSS=95384 KiB

PASS execution
```

판정: 통과
