# GPT 반복 풀이·검증 v3 — 편집자 검토용

기준 Claude 저장소: `dremdeveloper/problem_test` (`8beb9f6c412bf8d2aae726bf9674d6faf59c11fe`). 기존 결과 및 원고는 변경하지 않는다.

## 실험 범위와 결과

- 21개 폴더 × 10개 검증 그룹 = **210/210 통과**. 1개 그룹에 여러 입력/시드/전수 검사가 포함되는 경우가 있다.
- 이는 동일 GPT 세션에서 작성한 검증 및 대안 풀이 코드의 실행 기록이다. 독립 GPT 모델 응답 210회 또는 독립 풀이 210개가 아니다. Claude의 모델 응답 성공률과 비교하지 않는다.
- v1의 전체 규모 풀이와 v2의 수정 결과를 보존한다. v3에서는 일부 소형 입력, 수학적 동치, 구현 교차 비교를 추가했다. 210개 그룹 통과가 모든 원래 조건 통과를 뜻하지 않는다. 특히 01은 해시 함수 단위 검증, 02 원형은 소형 정렬 검증이며 전체 규모 결과는 v1 기록을 참조한다.
- 실행 기록은 `verification_v3.log`, 기계 판독용 데이터는 `validation_v3.json`, 재현 코드는 `verify_v3.py`에 있다. 각 문제의 `gpt_experiment/ai_experiment/validation_v3/` 아래에 case01~case10과 요약을 기록했다.
- 추가 검증: [n17_v3.c](../15_nqueen_speed/gpt_experiment/check/n17_v3.c)를 gcc -std=c99 -O3 -fopenmp로 실행한 N=17 실측은 95,815,104개, 탐색 상태 4,276,033,037개, 스레드 요청 4개, 18.597508초. 실행 시간은 환경에 종속되므로 v1 시간과 직접 성능 비교하지 않는다.

## 문제별 실행 결과

| 번호 | v3 검증 그룹 | 판정 | 근거 |
|---|---|---:|---|
| 01_hash_flooding | 해시 독립 계산·초깃값 검증 | 10/10 | [기록](../01_hash_flooding/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 02_quicksort_killer | 소형 정렬·중복 키 qsort 대조 | 10/10 | [기록](../02_quicksort_killer/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 02b_introsort_defense | 비교자·다중집합·경계 | 10/10 | [기록](../02b_introsort_defense/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 03_coin_greedy_check | C/Python Pearson/DP 대조 | 10/10 | [기록](../03_coin_greedy_check/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 04_meeting_min_overlap | 동률 전수·순서 및 시각 변환 | 10/10 | [기록](../04_meeting_min_overlap/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 05_stress_test_factory | 균등 표본·1-minimal 축소 | 10/10 | [기록](../05_stress_test_factory/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 06_stack_sortable | 경로 DP·카탈란·순열 전수 | 10/10 | [기록](../06_stack_sortable/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 06b_stack_capacity | 경로 DP·카탈란·순열 전수 | 10/10 | [기록](../06b_stack_capacity/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 07_josephus | 축소식/O(N)/제거 시뮬레이션 | 10/10 | [기록](../07_josephus/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 08_quicksort_exact_average | 정확한 평균·점화식·전수 | 10/10 | [기록](../08_quicksort_exact_average/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 09_heap_insert_vs_build | 동일 입력·힙 성질·다중집합 | 10/10 | [기록](../09_heap_insert_vs_build/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 10_tallest_avl | 최소 AVL·매 삽입 균형 | 10/10 | [기록](../10_tallest_avl/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 11_nqueen_no_formula | 비트마스크/집합 백트래킹 | 10/10 | [기록](../11_nqueen_no_formula/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 11b_search_tree_estimate | 전방 DP/메모이제이션 | 10/10 | [기록](../11b_search_tree_estimate/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 12_linear_probing | 적재율 4종·독립 시드 | 10/10 | [기록](../12_linear_probing/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 12b_probing_key_patterns | 군집 스캔/직접 탐사 대조 | 10/10 | [기록](../12b_probing_key_patterns/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 13_8puzzle_all_states | 독립 BFS 전체 히스토그램·목표 재라벨 | 10/10 | [기록](../13_8puzzle_all_states/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 14_2x2_cube | 독립 3D 스티커 모델 | 10/10 | [기록](../14_2x2_cube/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 15_nqueen_speed | 대칭·스레드 1/2/4 일치 | 10/10 | [기록](../15_nqueen_speed/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 16_dijkstra_1m | 배열/힙/거리 레이블 증명 | 10/10 | [기록](../16_dijkstra_1m/gpt_experiment/ai_experiment/validation_v3/summary.md) |
| 17_text_diff | 양방향 복원·독립 LCS DP | 10/10 | [기록](../17_text_diff/gpt_experiment/ai_experiment/validation_v3/summary.md) |

## 수정의 실측 근거

### 12번 이전 안(12_linear_probing): 단일 시드 오차 강제는 잘못된 판정

적재율 0.7에서 seed=1의 성공 탐사 평균은 2.232465, 이론값은 2.166667, 차이는 0.065798이다. GPT 최초 풀이에서 사용한 단일 실험 오차 0.05 이하라는 조건이면 정상 코드가 실패한다. 10개 시드를 기록하고 평균 및 분산을 해석하는 활동으로 바꾼다. 큰 적재율에서 이론값보다 일방적으로 크게 나온다고 쓰지 않는다.

### 14번: 알려진 상태 수와 최대 거리만으로는 충분하지 않다

C 코드의 조각 이동표를 별도의 좌표/스티커 회전 모델로 유도해 비교했다. 10개 시드, 각각 1,000번 면 회전을 적용하여 위치와 방향이 모두 일치했다. HTM/QTM 전체 히스토그램을 새로 출력했다. 독자가 회전 정의를 검증하도록 독립 스티커 모델 또는 제공된 전이 검증 도구를 활용한다.

### 13번: 메모리를 줄인 풀이와 독립 BFS의 결과 일치

튜플과 사전 기반 BFS를 참조 풀이로 사용하고, 기존 순열 랭크 거리 배열 풀이를 목표 숫자 재라벨 10종으로 대조했다. 전체 거리별 개수가 일치한다. 거리 배열 362,880바이트, 별도 큐 없음. 목표의 빈칸 위치를 동일한 모서리로 유지했다. 목표 재라벨은 그래프 동형이므로 서로 다른 구조의 퍼즐에 대한 실험은 아니다.

### 15번: 하드웨어가 아니라 탐색량과 정확성을 평가

N=5~14에서 1/2/4 스레드 모두 해와 방문 수가 동일했다. N>=8에서 대칭 탐색 방문량은 기준의 65% 이하였다. N=17에서도 정답을 직접 재확인했다. 이 기준은 기존 속도 10배 목표보다 재현성이 높다. 시간은 비교표에 보고하되 일정 배수의 시간 개선을 합격 필수조건으로 두지 않는다.

### 05·16·17번: 답보다 검증 도구의 품질

05: 트리 모양 빈도 20,000개씩 열 그룹, 배열/트리 축소 후 1-minimal 확인. 카이제곱은 기술통계로 기록하며 단독 합격 기준이 아니다. 16: 시작과 목적지가 같은 사례, 1행 격자 등 경계 포함, 배열과 힙 결과 및 거리 레이블 검증. 17: 빈 파일, 충돌하는 줄, 중복 줄, +와 -로 시작하는 줄, 최대 길이, 한국어, 두 무작위 파일을 독립 LCS DP 및 양방향 복원으로 검사했다.

## 아직 구별해야 하는 것

- 원고 `appendix_final.md`를 통째로 다시 작성한 것이 아니다. 17개 채택 및 상세 개정 조건은 `REVISION_REPORT.md`, 문제별 `problem_v2.md`, `FINAL_PROBLEM_RECOMMENDATIONS.md` 참조.
- C 이외의 언어로 검증 도구를 작성한 경우가 있고, 학생용 C 구현은 기존 코드 및 추가 자료를 참조한다. 모든 대안 풀이가 독립 C 솔루션인 것은 아니다.
- 02 원형, 06b, 11 원형, 12 원형은 비교/확장용이다. 17개 채택 안은 02b, 11b, 12b를 활용한다.
- 이 보고서는 GPT 실험 당시의 기록이다. 두 실험을 검토한 결론은 [문제별 종합 판단](../COMPARISON.md)에 있다.
