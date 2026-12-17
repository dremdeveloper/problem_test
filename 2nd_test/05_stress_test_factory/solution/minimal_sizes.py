# 문제 05: 그리디 동전의 1-최소 반례가 지우는 순서에 따라 크기가 달라지는 예를 모든 순서로 확인한다.
import functools, itertools
def opt(C, x):
    d = [0] + [99] * x
    for i in range(1, x + 1): d[i] = min([d[i - c] + 1 for c in C if c <= i], default=99)
    return d[x]
def greedy(C, x):
    k = 0
    for c in sorted(C, reverse=True): k += x // c; x %= c
    return k
def ends(C, x):
    """1원을 뺀 동전을 하나씩 지우며 반례가 유지되는 길을 모두 따라가 도착하는 1-최소 반례의 집합"""
    @functools.lru_cache(None)
    def e(C):
        n = [q for q in (tuple(y for y in C if y != d) for d in C if d != 1) if opt(q, x) != greedy(q, x)]
        return frozenset([C]) if not n else frozenset().union(*map(e, n))
    return e(tuple(sorted(C)))
C, x = (1, 3, 4, 5, 6), 8
print("금액", x, "동전", C, "그리디", greedy(C, x), "최적", opt(C, x))
for q in sorted(ends(C, x), key=lambda q: (len(q), q)): print("  1-최소:", q, "그리디", greedy(q, x), "최적", opt(q, x))
