# 문제 09 힙은 하나씩 넣어도 빠를까? (08장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/09_heap_insert_vs_build/record.md) · [수정 기록](../gpt_experiment/09_heap_insert_vs_build/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/09_heap_insert_vs_build/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)의 A.2 문제 09입니다.

측정값은 난수와 환경에 따라 소수점 둘째 자리 정도 흔들리므로, 확인 도구 대신 아래 값과 비슷한 범위인지 봅니다.

## 풀이(solution/)

heap_compare.c는 08장과 같은 1번부터 시작하는 배열 힙으로, 하나씩 삽입과 상향식(build_max_heap)의 비교 횟수를 잽니다. 비교는 원소 두 개를 비교할 때마다 셉니다.

| N | 무작위, 하나씩 삽입 | 무작위, 상향식 | 평균 올라간 단계 | 오름차순, 하나씩 삽입 | log₂N |
| ----: | ----: | ----: | ----: | ----: | ----: |
| 10,000 | 2.276 | 1.879 | 1.277 | 11.363 | 13.29 |
| 100,000 | 2.279 | 1.880 | 1.279 | 14.689 | 16.61 |
| 1,000,000 | 2.281 | 1.881 | 1.281 | 17.951 | 19.93 |

무작위 데이터는 다섯 번 잰 평균입니다. 상향식의 비교 횟수가 2(N − 1)을 넘는 N은 N = 1~5,000(오름차순 데이터)에서 하나도 없었습니다.

```
bin/09_heap_compare
```
