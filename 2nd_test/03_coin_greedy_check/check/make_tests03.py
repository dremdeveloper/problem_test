"""문제 03 확인 데이터(in03.txt, ans03.txt)를 다시 만드는 스크립트.

in03.txt: 한 줄에 체계 하나. '동전 종류 수, 큰 단위부터 나열한 동전'. 모두 1,012개.
  7·5·1원, 25·10·5·1원, 500·100·50·10·1원, 4·3·1원, 시험용 체계,
  무작위 작은 체계 1,000개(가장 큰 단위 200 이하), 동전이 50종류인 체계 3개,
  경계 체계 4개(1원 하나, 2·1원, 가장 큰 두 단위가 10억 근처인 체계 2개).
ans03.txt: 줄마다 그리디가 틀리는 가장 작은 금액, 없으면 0.

답은 C 풀이와 따로, 이 파일 안의 피어슨(Pearson) 방법으로 계산합니다.
가장 큰 단위가 200 이하인 체계는 금액을 하나씩 확인하는 동적 계획법과도 모두 대조합니다.
실행: python3 make_tests03.py   (이 파일이 있는 폴더에 두 파일을 씁니다)
"""
import os, random

def greedy(x, coins):
    cnt = []
    for c in coins:
        cnt.append(x // c)
        x %= c
    return cnt

def pearson(coins):
    """coins는 큰 단위부터. 그리디가 틀리는 가장 작은 금액, 없으면 0."""
    n = len(coins)
    best = 0
    for i in range(1, n):
        g = greedy(coins[i - 1] - 1, coins)
        for j in range(i, n):
            m = g[:j] + [g[j] + 1] + [0] * (n - j - 1)
            x = sum(a * c for a, c in zip(m, coins))
            if sum(greedy(x, coins)) > sum(m) and (best == 0 or x < best):
                best = x
    return best

def by_dp(coins):
    """금액을 하나씩 확인. 가장 큰 단위 두 개의 합까지만 보면 충분합니다(Kozen-Zaks)."""
    top = coins[0] + (coins[1] if len(coins) > 1 else 0)
    INF = float('inf')
    opt = [0] + [INF] * top
    for x in range(1, top + 1):
        opt[x] = min(opt[x - c] + 1 for c in coins if c <= x)
        if sum(greedy(x, coins)) > opt[x]:
            return x
    return 0

def main():
    rnd = random.Random(20261212)
    systems = [[7, 5, 1], [25, 10, 5, 1], [500, 100, 50, 10, 1], [4, 3, 1],
               [999999997, 999999937, 500000003, 7, 1]]
    for _ in range(1000):
        k = rnd.randint(1, 7)
        systems.append(sorted(set(rnd.sample(range(2, 201), k)) | {1}, reverse=True))
    systems.append(sorted({1} | {2 ** e for e in range(1, 30)} | set(rnd.sample(range(2, 10 ** 9), 20)), reverse=True)[:49] + [1])
    for _ in range(2):
        systems.append(sorted({1} | set(rnd.sample(range(2, 10 ** 9 + 1), 49)), reverse=True))
    assert len(systems) == 1008 and all(len(set(x)) == len(x) == 50 for x in systems[-3:])
    systems += [[1], [2, 1], [10 ** 9, 999999999, 1], [10 ** 9, 1]]
    ans = []
    checked = 0
    for s in systems:
        a = pearson(s)
        if s[0] <= 200:
            assert by_dp(s) == a, s
            checked += 1
        ans.append(a)
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, 'in03.txt'), 'w') as f:
        for s in systems:
            f.write(' '.join(map(str, [len(s)] + s)) + '\n')
    with open(os.path.join(here, 'ans03.txt'), 'w') as f:
        for a in ans:
            f.write(f'{a}\n')
    print(f'체계 {len(systems)}개, 동적 계획법과 대조 {checked}개, 반례 있는 체계 {sum(1 for a in ans if a)}개')

if __name__ == '__main__':
    main()
