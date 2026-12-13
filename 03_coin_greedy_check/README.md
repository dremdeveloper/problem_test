# 문제 03 그리디가 틀리는 동전 체계 판별하기 (15장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/03_coin_greedy_check/record.md) · [수정 기록](../gpt_experiment/03_coin_greedy_check/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/03_coin_greedy_check/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.1 문제 03입니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| in03.txt | 동전 체계 1,008개. 한 줄에 '동전 종류 수, 큰 단위부터 나열한 동전' |
| ans03.txt | 줄마다 그리디가 틀리는 가장 작은 금액. 없으면 0 |
| make_tests03.py | 두 파일을 다시 만드는 스크립트(씨앗 20261212). 답은 파이썬으로 따로 짠 피어슨의 방법으로 만들고, 가장 큰 단위가 200 이하인 체계(무작위 1,000개 포함)는 금액을 하나씩 확인하는 동적 계획법과 모두 대조했습니다. C 풀이(coin_answer.c)의 출력과도 1,008줄 모두 같습니다. |

들어 있는 체계: 7·5·1원, 25·10·5·1원, 500·100·50·10·1원, 4·3·1원, 시험용 체계, 무작위 작은 체계 1,000개, 동전이 50종류인 체계 3개.

```
./내프로그램 < check/in03.txt > my03.txt
diff my03.txt check/ans03.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| coin_check.c | 몸풀기 판별기(동적 계획법)와 피어슨의 O(n³) 방법을 함께 실행하고 대조 | 7·5·1원은 둘 다 10원. 시험용 체계 1,000,000,006원(그리디 4개, 최적 2개). 동적 계획법이 봐야 할 범위는 1,999,999,934원까지. 무작위 체계 3,000개 중 2,432개에 반례, 두 방법 불일치 0. 50종류도 0.0003초 |
| coin_answer.c | 채점 형식 풀이. 표준 입력의 체계마다 답을 한 줄씩 출력 | ans03.txt와 같음 |

```
bin/03_coin_check
bin/03_coin_answer < 03_coin_greedy_check/check/in03.txt | diff - 03_coin_greedy_check/check/ans03.txt
```

AI 실험(ai_experiment 폴더)에서 받은 코드 10개는 모두 피어슨 방식이었고, 그중 세 개(run01, 05, 10)를 직접 짠 파이썬 동적 계획법과 무작위 체계 300개로 다시 대조했을 때 불일치는 없었습니다.
