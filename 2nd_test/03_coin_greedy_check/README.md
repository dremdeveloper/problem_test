# 문제 03 그리디가 틀리는 동전 체계 판별하기 (15장)

**유지, 오류 수정**　필요 없는 64비트 조건을 범위를 따지는 질문으로 바꾸고, 시험 파일에 빠져 있던 경계 체계를 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/03_coin_greedy_check/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans03.txt | 줄마다 가장 작은 반례 금액, 없으면 0 |
| check/in03.txt | 동전 체계 1,012개(1차의 1,008개에 경계 체계 4개를 더함) |
| check/make_tests03.py | 두 파일을 다시 만드는 스크립트 |

```sh
./my_program < check/in03.txt > my03.txt
diff my03.txt check/ans03.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/coin.c | 판별 프로그램과 동적 계획법 대조(`--stress 개수`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

후보가 이 꼴에 한정된다는 증명은 책에 싣지 않았습니다. 수업에서 증명까지 다루려면 피어슨의 논문을 따로 안내해야 합니다.
