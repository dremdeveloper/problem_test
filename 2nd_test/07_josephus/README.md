# 문제 07 요세푸스 문제의 생존자 (04장)

**유지, 도구 수정**　K = 1을 처리하지 않은 코드가 통과하던 시험 파일을 고치고 입력 범위를 명시했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/07_josephus/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans07.txt | 줄마다 생존자 번호 |
| check/in07.txt | 'N K' 611줄(1차의 605줄에 경계 6줄을 더함) |
| check/make_tests07.py | 두 파일을 다시 만드는 스크립트(구체수학의 공식과 시뮬레이션 사용) |

```sh
./my_program < check/in07.txt > my07.txt
diff my07.txt check/ans07.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/josephus.c | 빠른 풀이, 원형 연결 리스트, O(N) 점화식의 대조(`--stress`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

K가 수십만을 넘으면 O(K log N)도 느려집니다. 시험 파일은 K를 1,000까지로 정했습니다.
