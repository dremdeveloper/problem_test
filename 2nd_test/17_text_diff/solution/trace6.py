# 문제 17: 6줄짜리 예에서 가운데 지점을 찾는 표
def L(a, b):
    p = [0] * (len(b) + 1)
    for x in a:
        q = [0]
        for j, y in enumerate(b): q.append(p[j] + 1 if x == y else max(p[j + 1], q[j]))
        p = q
    return p[-1]
a = open(__file__.rsplit("/", 2)[0] + "/check/example_old.txt").read().split()
b = open(__file__.rsplit("/", 2)[0] + "/check/example_new.txt").read().split()
f = [L(a[:3], b[:j]) for j in range(len(b) + 1)]; g = [L(a[3:], b[j:]) for j in range(len(b) + 1)]
print("원래", a, "새", b); print("앞", f); print("뒤", g); print("합", [x + y for x, y in zip(f, g)])
