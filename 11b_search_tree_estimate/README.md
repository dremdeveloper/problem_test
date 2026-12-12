# 문제 11 끝까지 돌리기 전에 탐색 크기 재기 (12장, 14장)

판단: 교체했습니다. 원래 문제는 N-Queen 탐색 크기의 공식을 찾는 것이었는데, 알려진 공식이 없어 정답을 확인할 수 없었습니다(11_nqueen_no_formula 폴더의 실험에서 AI 10번 모두 "알려진 공식 없음"). 이 폴더의 첫 안(N-Queen 호출 수 짐작, ai_experiment에 실험 기록)은 AI가 10번 모두 실제 값과 가깝게 맞혀 고쳐지지 않았습니다. 그래서 12장 부분집합 합 백트래킹의 호출 수를 짐작, 커누스 추정, 표 채우기로 정확히 세는 문제로 바꿨습니다. 정답이 하나로 정해지고, 커누스 추정이 왜 작게 나오는지 따지는 일이 독자에게 남습니다. 이 새 문제로는 아직 AI 반복 실험을 하지 않았습니다. AI 활용 방식은 예측형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/in11.txt | N과 목푯값 쌍 12개(N 최대 100) |
| check/ans11.txt | 호출 수(가장 큰 값은 30자리) |
| solution/subset_calls.c | 12장 backtrack( )을 그대로 돌려 호출 수와 해의 수를 셉니다. |
| solution/subset_dp.c | 표 채우기로 호출 수를 정확히 셉니다. 답안 프로그램입니다(큰 수는 자릿수 배열로 다룸). |
| solution/subset_knuth.c | 커누스 추정. 경로 수를 10배씩 늘려 가며 평균을 보여 줍니다. |
| solution/subset_knuth_spread.c | 경로마다 나온 추정값의 분포를 봅니다. |
| solution/subset_subtree.c | 탐색 나무가 한쪽으로 얼마나 쏠렸는지 봅니다. |
| solution/knuth_common.h | 위 프로그램들이 함께 쓰는 코드 |
| solution/count_calls.c, knuth_estimate.c | 원래 11번(N-Queen) 확인용. 원고에서는 쓰지 않습니다. |

## 실행

```sh
make
bin/11_subset_dp < 11b_search_tree_estimate/check/in11.txt > work/11.txt
diff work/11.txt 11b_search_tree_estimate/check/ans11.txt && echo 통과
bin/11_subset_calls 20 60
bin/11_subset_calls 36 250        # 약 12초
bin/11_subset_knuth 36 250 1000000
bin/11_subset_knuth_spread 36 250 1000000 6291760698
bin/11_subset_subtree 36 250 3
```

## 확인한 값

- N = 20, 목푯값 60: 50,643번
- N = 36, 목푯값 250: 6,291,760,698번, 해 187,385,984개, 끝까지 돌려 11.5초, 표 채우기 0.6밀리초
- N = 100, 목푯값 2525: 318,205,617,649,573,755,045,624,413,002번
- 커누스 추정(경로 1,000만 개, 씨앗 1~10): 11억~50억으로 10번 모두 정확한 값보다 21~81% 작음
- 경로 100만 개: 정확한 값 이상을 낸 경로 0.15%, 그 경로들이 추정값 합의 99.1%. 중앙값은 정확한 값의 약 3 × 10<sup>-7</sup>배
- 첫 갈림길의 하위 트리 36개 중 가장 큰 것이 전체의 49.3%
