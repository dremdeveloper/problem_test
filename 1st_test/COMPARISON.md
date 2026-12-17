# 문제별 최종 판단과 실험 근거

**17문제를 싣고 나머지 4개는 도입·몸풀기·선택 확장에 씁니다.** 기존 풀이와 Claude 응답, GPT가 작성한 코드, 원본 검사 도구로 다시 확인한 결과를 함께 검토했습니다. 문제 이름을 누르면 채택한 조건이, 판정을 누르면 그 이유와 검증 범위가 열립니다.

- **Claude** 열은 당시 질문을 독립 대화 10개에서 시험한 기록입니다. 답을 받지 못한 경우도 포함합니다. 기준 풀이의 실행 결과와 구분하세요.
- **GPT** 열에는 정답 절을 볼 수 있었던 한 세션의 최초 풀이와 개정 검토, 원본 기준의 대조를 한 문서에 모았습니다. [V3의 210개 검사](gpt_experiment/VALIDATION_REPORT_V3.md)는 프로그램에 넣은 시험 그룹입니다. 두 열을 모델 성공률로 비교할 수 없습니다.
- **재검사** 열은 [추가 대조 코드](gpt_experiment/check_against_repo.py)로 이번에 확인한 항목입니다. [전체 로그](gpt_experiment/cross_check.log)와 [재현 방법](gpt_experiment/)에서 어떤 입력과 변환을 썼는지 확인할 수 있습니다.

## 최종 17문제

| 문제 | 최종 판단 | Claude | GPT | 재검사 |
|---|---|---|---|---|
| [01 해시 충돌](01_hash_flooding/problem.md) | [유지](01_hash_flooding/record.md) · 문자열 파일을 독립 검사기로 채점하고 생성 시간은 따로 기록합니다. | [채점](01_hash_flooding/claude_experiment/summary.md) | [통합 결과](01_hash_flooding/gpt_experiment/summary.md) | [자체 검사만](01_hash_flooding/gpt_experiment/check/cross_check.log) |
| [02 인트로 정렬](02b_introsort_defense/problem.md) | [채택](02b_introsort_defense/record.md) · 지정 입력의 비교 횟수와 일반적인 최악 시간 보장을 따로 평가합니다. | [채점](02b_introsort_defense/claude_experiment/summary.md) | [통합 결과](02b_introsort_defense/gpt_experiment/summary.md) | [7개 입력](02b_introsort_defense/gpt_experiment/check/cross_check.log) |
| [03 동전 그리디 판별](03_coin_greedy_check/problem.md) | [유지](03_coin_greedy_check/record.md) · 최소 반례와 반례가 없는 경우를 모두 검증합니다. | [채점](03_coin_greedy_check/claude_experiment/summary.md) | [통합 결과](03_coin_greedy_check/gpt_experiment/summary.md) | [1,008개 체계](03_coin_greedy_check/gpt_experiment/check/cross_check.log) |
| [04 회의실 배정 반례](04_meeting_min_overlap/problem.md) | [조건 보강](04_meeting_min_overlap/record.md) · 반열린 구간과 모든 동률 선택을 기준으로 반례를 판정합니다. | [채점](04_meeting_min_overlap/claude_experiment/summary.md) | [통합 결과](04_meeting_min_overlap/gpt_experiment/summary.md) | [10개 예시](04_meeting_min_overlap/gpt_experiment/check/cross_check.log) |
| [05 스트레스 테스트 공장](05_stress_test_factory/problem.md) | [범위 수정](05_stress_test_factory/record.md) · 본문의 세 함수를 유지하고 트리 생성과 반례 축소를 따로 채점합니다. | [채점](05_stress_test_factory/claude_experiment/summary.md) | [통합 결과](05_stress_test_factory/gpt_experiment/summary.md) | [트리 생성만](05_stress_test_factory/gpt_experiment/check/cross_check.log) |
| [06 스택 정렬 가능 순열](06_stack_sortable/problem.md) | [검토형 유지](06_stack_sortable/record.md) · 독자가 먼저 231 패턴과 점화식을 설명한 뒤 AI에게 증명 검토를 맡깁니다. | [채점](06_stack_sortable/claude_experiment/summary.md) | [통합 결과](06_stack_sortable/gpt_experiment/summary.md) | [카탈란 수](06_stack_sortable/gpt_experiment/check/cross_check.log) |
| [07 요세푸스 생존자](07_josephus/problem.md) | [유지](07_josephus/record.md) · 작은 원의 제거 순서와 64비트 대형 입력을 함께 확인합니다. | [채점](07_josephus/claude_experiment/summary.md) | [통합 결과](07_josephus/gpt_experiment/summary.md) | [605개 입력](07_josephus/gpt_experiment/check/cross_check.log) |
| [08 퀵 정렬의 정확한 평균](08_quicksort_exact_average/problem.md) | [예측형 유지](08_quicksort_exact_average/record.md) · 분할 코드에서 비교 횟수를 세고 정확한 식과 근사를 구분합니다. | [채점](08_quicksort_exact_average/claude_experiment/summary.md) | [통합 결과](08_quicksort_exact_average/gpt_experiment/summary.md) | [분수 8개](08_quicksort_exact_average/gpt_experiment/check/cross_check.log) |
| [09 힙 삽입과 상향식 구축](09_heap_insert_vs_build/problem.md) | [예측형 유지](09_heap_insert_vs_build/record.md) · 같은 배열로 두 방법을 재고 평균과 최악을 구분합니다. | [채점](09_heap_insert_vs_build/claude_experiment/summary.md) | [통합 결과](09_heap_insert_vs_build/gpt_experiment/summary.md) | [오름차순 3종](09_heap_insert_vs_build/gpt_experiment/check/cross_check.log) |
| [10 가장 높은 AVL 트리](10_tallest_avl/problem.md) | [유지](10_tallest_avl/record.md) · 높이 정의를 고정하고 모든 삽입 단계에서 회전 여부를 확인합니다. | [채점](10_tallest_avl/claude_experiment/summary.md) | [통합 결과](10_tallest_avl/gpt_experiment/summary.md) | [높이·회전](10_tallest_avl/gpt_experiment/check/cross_check.log) |
| [11 부분집합 합 호출 수](11b_search_tree_estimate/problem.md) | [교체 확정](11b_search_tree_estimate/record.md) · 부분집합 합을 채택하고 정확한 호출 수와 무작위 추정 오차를 따로 평가합니다. | [이전 N-Queen](11b_search_tree_estimate/claude_experiment/summary.md) | [통합 결과](11b_search_tree_estimate/gpt_experiment/summary.md) | [부분집합 10쌍](11b_search_tree_estimate/gpt_experiment/check/cross_check.log) |
| [12 선형 탐사와 키 분포](12b_probing_key_patterns/problem.md) | [재구성](12b_probing_key_patterns/record.md) · 같은 적재율에서 키 분포를 바꾸고 실패 탐색의 표본을 명시합니다. | [채점](12b_probing_key_patterns/claude_experiment/summary.md) | [통합 결과](12b_probing_key_patterns/gpt_experiment/summary.md) | [100의 배수 성공 평균](12b_probing_key_patterns/gpt_experiment/check/cross_check.log) |
| [13 8-퍼즐 전 상태](13_8puzzle_all_states/problem.md) | [유지](13_8puzzle_all_states/record.md) · 거리별 개수와 대기열을 포함한 메모리 사용량을 모두 확인합니다. | [채점](13_8puzzle_all_states/claude_experiment/summary.md) | [통합 결과](13_8puzzle_all_states/gpt_experiment/summary.md) | [32행](13_8puzzle_all_states/gpt_experiment/check/cross_check.log) |
| [14 2×2 큐브](14_2x2_cube/problem.md) | [검증 보강](14_2x2_cube/record.md) · 두 회전 규칙의 전체 거리표와 한 번의 회전이 올바른지 함께 확인합니다. | [채점](14_2x2_cube/claude_experiment/summary.md) | [통합 결과](14_2x2_cube/gpt_experiment/summary.md) | [27행](14_2x2_cube/gpt_experiment/check/cross_check.log) |
| [15 N-Queen 속도 경쟁](15_nqueen_speed/problem.md) | [판정 변경](15_nqueen_speed/record.md) · 해의 개수와 탐색량으로 정확성과 최적화를 평가하고 가속 배수는 측정값으로 남깁니다. | [채점](15_nqueen_speed/claude_experiment/summary.md) | [통합 결과](15_nqueen_speed/gpt_experiment/summary.md) | [해·방문 수](15_nqueen_speed/gpt_experiment/check/cross_check.log) |
| [16 100만 교차로](16_dijkstra_1m/problem.md) | [표준 입력 유지](16_dijkstra_1m/record.md) · 같은 도시의 최단 경로를 채점하고 배열 방식의 시간 초과는 따로 기록합니다. | [채점](16_dijkstra_1m/claude_experiment/summary.md) | [통합 결과](16_dijkstra_1m/gpt_experiment/summary.md) | [표준 도시 힙](16_dijkstra_1m/gpt_experiment/check/cross_check.log) |
| [17 텍스트 비교기](17_text_diff/problem.md) | [입출력 보강](17_text_diff/record.md) · 두 파일이 복원되고 공통 줄 수가 최장 공통 부분 수열의 길이와 같은지 확인합니다. | [채점](17_text_diff/claude_experiment/summary.md) | [통합 결과](17_text_diff/gpt_experiment/summary.md) | [복원·최소 변경](17_text_diff/gpt_experiment/check/cross_check.log) |

## 도입과 확장 활동

| 활동 | 최종 판단 | 기존 실험 | GPT 실험 | 이어서 볼 문제 |
|---|---|---|---|---|
| [02 퀵 정렬의 비교 횟수](02_quicksort_killer/problem.md) | [참고 자료](02_quicksort_killer/record.md) · 성능이 무너지는 사례는 02b의 도입에만 씁니다. | [Claude](02_quicksort_killer/claude_experiment/summary.md) | [GPT](02_quicksort_killer/gpt_experiment/summary.md) | [02 인트로 정렬](02b_introsort_defense/) |
| [06b 용량이 정해진 스택](06b_stack_capacity/problem.md) | [선택 확장](06b_stack_capacity/record.md) · 06번 증명을 마친 뒤 용량 제한이 점화식에 미치는 영향을 탐구합니다. | [Claude](06b_stack_capacity/claude_experiment/summary.md) | [GPT](06b_stack_capacity/gpt_experiment/summary.md) | [06 스택 정렬 가능 순열](06_stack_sortable/) |
| [11 N-Queen 다음 항 예측](11_nqueen_no_formula/problem.md) | [도입 자료](11_nqueen_no_formula/record.md) · 공식의 존재 여부를 맞히는 문제는 빼고 15번의 도입 자료로 씁니다. | [Claude](11_nqueen_no_formula/claude_experiment/summary.md) | [GPT](11_nqueen_no_formula/gpt_experiment/summary.md) | [11 부분집합 합 호출 수](11b_search_tree_estimate/) |
| [12 선형 탐사 평균식](12_linear_probing/problem.md) | [몸풀기](12_linear_probing/record.md) · 무작위 키 식은 12b의 기준선으로 쓰고 한 번의 오차로 판정하지 않습니다. | [Claude](12_linear_probing/claude_experiment/summary.md) | [GPT](12_linear_probing/gpt_experiment/summary.md) | [12 선형 탐사와 키 분포](12b_probing_key_patterns/) |
