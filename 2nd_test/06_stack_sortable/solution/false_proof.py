# 문제 06 추가 활동: "이웃한 세 수만 보면 된다"는 틀린 주장이 어디서 깨지는지 센다.
from itertools import permutations, combinations
def ok(p):
    s=[];n=1
    for x in p:
        s.append(x)
        while s and s[-1]==n: s.pop();n+=1
    return not s
for N in range(1,9):
    bad=[p for p in permutations(range(1,N+1)) if not any(p[i+2]<p[i]<p[i+1] for i in range(N-2)) and not ok(p)]
    print(f'N={N}: 이웃한 세 수 검사는 통과하지만 정렬할 수 없는 순열 {len(bad)}개', bad[:4])
