# 스택 하나로 정렬할 수 있는 순열 세기
# python3 stack.py     -> N = 1~8(전수 조사)과 15(점화식)의 'N 개수'
# python3 stack.py k   -> 스택 크기를 K로 제한한 개수 'N K=1 K=2 ...'
import sys
from itertools import permutations


def simulate(p):
    """실제로 스택에 넣어 본다. (정렬 성공 여부, 스택에 동시에 담긴 최대 개수)"""
    stack = []
    need = 1
    depth = 0
    for x in p:
        stack.append(x)
        depth = max(depth, len(stack))
        while stack and stack[-1] == need:
            stack.pop()
            need += 1
    return not stack, depth


def has_pattern(p):
    """위치 i < j < k에서 p[k] < p[i] < p[j]인 세 수가 있는가"""
    n = len(p)
    for i in range(n):
        for j in range(i + 1, n):
            if p[j] > p[i]:
                for k in range(j + 1, n):
                    if p[k] < p[i]:
                        return True
    return False


def by_recurrence(n):
    """f(N) = sum f(k) * f(N-1-k)"""
    f = [1] + [0] * n
    for size in range(1, n + 1):
        f[size] = sum(f[k] * f[size - 1 - k] for k in range(size))
    return f[n]


def count_limited(n, limit):
    """높이가 0 이상 limit 이하이고 0으로 돌아오는 길이 2n 경로의 수"""
    ways = [0] * (limit + 1)
    ways[0] = 1
    for _ in range(2 * n):
        nxt = [0] * (limit + 1)
        for h, w in enumerate(ways):
            if w:
                if h < limit:
                    nxt[h + 1] += w
                if h > 0:
                    nxt[h - 1] += w
        ways = nxt
    return ways[0]


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "k":
        for n in list(range(1, 9)) + [15]:
            row = [count_limited(n, k) for k in range(1, n + 1)]
            if n <= 8:
                real = [0] * (n + 1)
                for p in permutations(range(1, n + 1)):
                    ok, depth = simulate(p)
                    if ok:
                        for k in range(depth, n + 1):
                            real[k] += 1
                if real[1:] != row:
                    print("불일치", n, real[1:], row, file=sys.stderr)
            print(n, *row)
        return

    for n in range(1, 9):
        count = 0
        mismatch = 0
        for p in permutations(range(1, n + 1)):
            ok, _ = simulate(p)
            count += ok
            if ok == has_pattern(p):
                mismatch += 1
        if mismatch or count != by_recurrence(n):
            print("불일치", n, mismatch, count, by_recurrence(n), file=sys.stderr)
        print(n, count)
    print(15, by_recurrence(15))


main()
