# 문제 12 선형 탐사 식이 맞는 조건 (13장)

**유지, 과제 교체**　차이가 나지 않는 두 평균의 차이를 설명하라는 과제를, 결과가 40,501과 1로 갈리는 과제로 바꿨습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/12b_probing_key_patterns/README.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　예측 10번 모두 맞음. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

이 문제는 정답 파일을 따로 두지 않습니다. 측정값이 난수에 따라 달라지므로 정답 확인의 표와 비교합니다.

```sh
정답 파일이 따로 없습니다. 정답 확인의 표와 비교하세요.
gcc -O2 solution/probe.c -o probe -lm && ./probe
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/probe.c | 12칸 측정과 다음에 들어올 키, 적재율별(`--load`), 최대공약수별(`--gcd`), 섞는 해시(`--mix`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

원래 원고의 두 표와 가중 평균 계산법은 changes_for_editor.md에 그대로 보존했습니다.
