#!/usr/bin/env python3
"""문제 07 확인 데이터(in07.txt, ans07.txt)를 다시 만드는 스크립트입니다.

입력은 'N K' 611줄입니다. N = 1~100과 K = 2~5의 모든 조합(400줄), 무작위 200줄, 10^18 규모 5줄,
경계 6줄(K = 1, N = 1, K > N, 10^18과 K = 1,000).
답은 풀이 코드(한 바퀴에 빠지는 사람을 한꺼번에 처리하는 점화식)와 일부러 다른 방법으로 계산합니다.
『구체수학Concrete Mathematics』 3.3절의 식 J = qN + 1 - D를 씁니다. D는 1에서 시작해
D <- ceil(qD / (q - 1))를 되풀이하다가 (q - 1)N보다 처음 커진 값입니다.
N = 1~100에서는 사람을 한 명씩 빼는 시뮬레이션과도 대조합니다.
실행: python3 make_tests07.py  (이 파일이 있는 폴더에 in07.txt와 ans07.txt를 씁니다)
"""
import os
import random


def concrete(n, q):
    """N명, q번째마다 제외할 때 생존자 번호(1부터)."""
    if q == 1:          # 차례대로 빠지므로 마지막 사람. 아래 식은 q >= 2에서만 성립
        return n
    d = 1
    while d <= (q - 1) * n:
        d = (q * d + q - 2) // (q - 1)   # ceil(qd / (q - 1))
    return q * n + 1 - d


def simulate(n, q):
    people = list(range(1, n + 1))
    i = 0
    while len(people) > 1:
        i = (i + q - 1) % len(people)
        people.pop(i)
    return people[0]


def main():
    rng = random.Random(20261212)
    cases = [(n, k) for n in range(1, 101) for k in range(2, 6)]
    for _ in range(200):
        k = rng.randint(2, 100)
        n = rng.randint(1, 10 ** rng.randint(1, 15))
        cases.append((n, k))
    cases += [(10 ** 18, 3), (10 ** 18, 2), (10 ** 18, 100),
              (999999999999999989, 7), (10 ** 18 - 1, 5)]
    cases += [(1, 1), (10, 1), (10 ** 18, 1), (1, 1000), (99, 1000), (10 ** 18, 1000)]

    checked = 0
    answers = []
    for n, k in cases:
        a = concrete(n, k)
        if n <= 100:
            assert a == simulate(n, k), (n, k)
            checked += 1
        answers.append(a)
    assert concrete(10 ** 18, 3) == 774011304974515843

    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "in07.txt"), "w") as f:
        f.writelines(f"{n} {k}\n" for n, k in cases)
    with open(os.path.join(here, "ans07.txt"), "w") as f:
        f.writelines(f"{a}\n" for a in answers)
    print(f"입력 {len(cases)}줄, 시뮬레이션과 대조 {checked}줄")


if __name__ == "__main__":
    main()
