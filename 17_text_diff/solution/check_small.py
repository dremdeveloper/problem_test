"""
문제 17: 작은 무작위 파일로 line_diff를 2차원 표 LCS와 대조합니다.
- 공통 줄 수가 2차원 표로 구한 최장 공통 부분 수열 길이와 같은지
- 출력에서 두 파일이 그대로 복원되는지(line_diff가 스스로 확인)
사용법: python3 check_small.py ./line_diff
"""
import random, subprocess, sys, tempfile, os, re

def lcs_len(a, b):
    prev = [0] * (len(b) + 1)
    for x in a:
        cur = [0]
        for j, y in enumerate(b, 1):
            cur.append(prev[j - 1] + 1 if x == y else max(prev[j], cur[j - 1]))
        prev = cur
    return prev[-1]

binary = sys.argv[1]
random.seed(17)
bad = 0
trials = 500
with tempfile.TemporaryDirectory() as d:
    old_path, new_path = os.path.join(d, "old.txt"), os.path.join(d, "new.txt")
    for t in range(trials):
        vocab = ["line%d" % k for k in range(random.randint(1, 8))]
        a = [random.choice(vocab) for _ in range(random.randint(0, 40))]
        b = [random.choice(vocab) for _ in range(random.randint(0, 40))]
        with open(old_path, "w") as f: f.write("".join(x + "\n" for x in a))
        with open(new_path, "w") as f: f.write("".join(x + "\n" for x in b))
        out = subprocess.run([binary, old_path, new_path, "--quiet"], capture_output=True, text=True).stdout
        common = int(re.search(r"공통 (\d+)", out).group(1))
        if common != lcs_len(a, b) or "통과" not in out:
            bad += 1
print("무작위 %d쌍 중 2차원 표 LCS와 다르거나 복원 실패: %d쌍" % (trials, bad))
