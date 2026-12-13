# 문제 08 퀵 정렬 비교 횟수의 정확한 공식 (09장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/08_quicksort_exact_average/record.md) · [수정 기록](../gpt_experiment/08_quicksort_exact_average/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/08_quicksort_exact_average/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)의 A.2 문제 08입니다.

정답이 분수 여덟 개와 식 하나라서 별도의 확인 도구 대신 아래 값과 원고의 정답 확인으로 맞춰 봅니다.

## 풀이(solution/)

exact_average.c는 09장 quickSort( )(마지막 원소 피벗, 09장 partition( ))로 N = 1~8의 모든 순열을 정렬해 평균 비교 횟수를 분수로 구하고, 식 2(N + 1)H(N) − 4N과 무작위 이진 탐색 트리의 평균 깊이 식 2(1 + 1/N)H(N) − 4를 대조한 뒤, N = 100만에서 비율을 식과 측정으로 비교합니다.

| N | 모든 순열의 평균 | 평균 깊이(루트 0) |
| ----: | :---- | :---- |
| 1 | 0 | 0 |
| 2 | 1 | 1/2 |
| 3 | 8/3 | 8/9 |
| 4 | 29/6 | 29/24 |
| 5 | 37/5 | 37/25 |
| 6 | 103/10 | 103/60 |
| 7 | 472/35 | 472/245 |
| 8 | 2369/140 | 2369/1120 |

N = 100만에서 평균 비교 횟수 ÷ N log₂N은 식으로 1.2435이고, 무작위 입력으로 세 번 잰 값은 1.1835, 1.2687, 1.2585였습니다. 근사식 2N ln N에서 나오는 1.3863보다 눈에 띄게 작습니다.

```
bin/08_exact_average
```
