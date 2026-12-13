# GPT-6.2 — run01

회의 12개 이하, 겹침 최소 선택을 매번 갱신하고 모든 동점 경로에서 최적 실패.

## 풀이
문서 정답 절에 이미 실린 11개 회의 예시를 사용했다(신규 독립 발견 아님). 비트마스크 전수 부분집합으로 최적해를, 최소 겹침 동점 전체 분기로 그리디 결과 집합을 검증했다. 반열린 구간, 중복 회의 허용.

## 코드
### check_examples.py
```python
from functools import lru_cache
from itertools import combinations
# Half-open meetings; duplicates are distinct meetings.
I=[(0,2),(3,5),(6,8),(9,11)]+[(1,4)]*3+[(4,7)]+[(7,10)]*3
n=len(I)
B=[sum(1<<j for j,(c,d) in enumerate(I) if i!=j and a<d and c<b) for i,(a,b) in enumerate(I)]
@lru_cache(None)
def greedy(mask):
    if not mask:return {0}
    v=[i for i in range(n) if mask>>i&1];m=min((B[i]&mask).bit_count() for i in v)
    return {1+k for i in v if (B[i]&mask).bit_count()==m for k in greedy(mask&~((1<<i)|B[i]))}
opt=max(len(c) for k in range(n+1) for c in combinations(range(n),k) if all(not(B[i]>>j&1) for i,j in combinations(c,2)))
print('meetings',I,'optimal',opt,'all greedy tie outcomes',greedy((1<<n)-1));assert max(greedy((1<<n)-1))<opt

```

## 실제 실행 결과
### results.txt
```text
meetings [(0, 2), (3, 5), (6, 8), (9, 11), (1, 4), (1, 4), (1, 4), (4, 7), (7, 10), (7, 10), (7, 10)] optimal 4 all greedy tie outcomes {3}
wall=1.51 sec peak_RSS=95508 KiB

PASS execution
```

판정: 검증 통과 / 신규 발견 아님
