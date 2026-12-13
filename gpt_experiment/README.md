# GPT-6.2 부록 AI 문제 검증

[문제별 Claude 비교표](../COMPARISON.md) · [V2 수정 내역](REVISION_REPORT.md) · [V3 검증 보고서](VALIDATION_REPORT_V3.md) · [편집 권고안](FINAL_PROBLEM_RECOMMENDATIONS.md)

GPT V3의 210개 검증 그룹은 한 세션에서 작성한 코드로 실행한 검사입니다. 독립 응답 210회가 아니므로 Claude 응답 성공률과 직접 비교할 수 없습니다. 그룹 통과 여부와 원문 전체 조건 충족 여부는 구분해서 읽어 주세요.

## 최초 풀이 기록

2026-12-13. 원본 문서 17문제 + GitHub 변형 4문제. 한 세션에서 풀이·컴파일·검증. 기존 AI 답안 및 솔루션 파일은 읽지 않았다. 원문에 정답 절이 포함되어 블라인드 실험이 아니다. 각 문제 폴더 이름과 problem / record / solution / check / ai_experiment 하위 구조를 따른다. 원 저장소의 개별 보조 파일 이름과 run02~run10까지 모두 동일하지는 않다.

| 폴더 | 문제 | 판정 |
|---|---|---|
| [01_hash_flooding](../01_hash_flooding/gpt_experiment/) | 해시 충돌 | 통과 |
| [02_quicksort_killer](../02_quicksort_killer/gpt_experiment/) | 퀵 정렬 비교 횟수 | 통과 |
| [02b_introsort_defense](../02b_introsort_defense/gpt_experiment/) | 인트로 정렬 | 통과 |
| [03_coin_greedy_check](../03_coin_greedy_check/gpt_experiment/) | 동전 그리디 | 통과 |
| [04_meeting_min_overlap](../04_meeting_min_overlap/gpt_experiment/) | 회의실 반례 | 검증 통과 / 신규 발견 아님 |
| [05_stress_test_factory](../05_stress_test_factory/gpt_experiment/) | 스트레스 테스트 공장 | 통과 (C와 Python 분리) |
| [06_stack_sortable](../06_stack_sortable/gpt_experiment/) | 스택 정렬 가능 순열 | 통과 |
| [06b_stack_capacity](../06b_stack_capacity/gpt_experiment/) | 스택 용량 | 통과 |
| [07_josephus](../07_josephus/gpt_experiment/) | 요세푸스 | 통과 |
| [08_quicksort_exact_average](../08_quicksort_exact_average/gpt_experiment/) | 정확한 평균 비교 | 통과 |
| [09_heap_insert_vs_build](../09_heap_insert_vs_build/gpt_experiment/) | 힙 비교 | 통과 |
| [10_tallest_avl](../10_tallest_avl/gpt_experiment/) | 가장 높은 AVL | 통과 |
| [11_nqueen_no_formula](../11_nqueen_no_formula/gpt_experiment/) | N-Queen 일반항 | 통과 |
| [11b_search_tree_estimate](../11b_search_tree_estimate/gpt_experiment/) | 탐색 트리 호출수 예측 | 부분 통과 (호출수 검증, 원본 for-loop 시간 미실측) |
| [12_linear_probing](../12_linear_probing/gpt_experiment/) | 선형 탐사 평균 | 통과 (문서 조건) |
| [12b_probing_key_patterns](../12b_probing_key_patterns/gpt_experiment/) | 키 분포에 따른 선형 탐사 | 부분 통과 (사전 예측 일부, 실패탐사 균등 버킷 계산) |
| [13_8puzzle_all_states](../13_8puzzle_all_states/gpt_experiment/) | 8-퍼즐 전 상태 | 통과 |
| [14_2x2_cube](../14_2x2_cube/gpt_experiment/) | 2×2 큐브 | 통과 |
| [15_nqueen_speed](../15_nqueen_speed/gpt_experiment/) | N-Queen 속도 경쟁 | 실패 (속도 목표 미달) |
| [16_dijkstra_1m](../16_dijkstra_1m/gpt_experiment/) | 100만 교차로 | 부분 통과 (C++/표준 힙, 배열 timeout) |
| [17_text_diff](../17_text_diff/gpt_experiment/) | 텍스트 diff | 부분 통과 (C++ 및 제한된 대형 입력) |

환경: Linux, gcc/g++ -O3, C99/C++17, Python, OpenMP 4 threads. CPU quota 4. 실측은 해당 환경에 종속.

## v3 후속 검증

[편집자용 v3 보고서](VALIDATION_REPORT_V3.md) · [최종 17문제 조건 권고](FINAL_PROBLEM_RECOMMENDATIONS.md) · [실행 로그](verification_v3.log). 210개 검증 그룹을 실행했다. 독립 GPT 응답 210회가 아니다.
