# hash31에서 길이가 다른 충돌 쌍이 초깃값을 바꾸면 갈라지는지 확인한다.
def h(s, x=0):
    for c in s:
        x = (x * 31 + ord(c)) % 2**32
    return x
for a, b in (("Aa", "BB"), ("JGvAXPe", "skjjZg")):
    print(a, b, "초깃값 0:", h(a), h(b), " 초깃값 1:", h(a, 1), h(b, 1))
