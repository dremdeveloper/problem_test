# 판정 기준 및 결과

> GPT 실험 당시의 검토 자료입니다. 기존 의견과 대조해 채택한 내용은 [문제별 최종 판단](../COMPARISON.md), 실제 조건은 [통합 원고](../appendix_final.md)에 있습니다.

| 폴더 | 요구 | 판정 |
|---|---|---|
|01_hash_flooding|FNV-1a 소문자 길이 ≤100, 서로 다른 문자열 32,768개, 생성 1초 이내. 31 해시 시드 방어도 확인.|통과|
|02_quicksort_killer|제시된 median-of-three + Lomuto 구현에서 1..20000 순열, 비교 ≥100,000,000.|통과|
|02b_introsort_defense|cmp만 사용하여 일곱 입력에서 비교 ≤4Nlog₂N 및 정렬 성공.|통과|
|03_coin_greedy_check|최대 50종, 단위 ≤10^9, 최소 반례를 1초 이내 찾기.|통과|
|04_meeting_min_overlap|회의 12개 이하, 겹침 최소 선택을 매번 갱신하고 모든 동점 경로에서 최적 실패.|검증 통과 / 신규 발견 아님|
|05_stress_test_factory|동일 노드 수 모든 이진 트리 모양 균등, 배열/트리 반례 축소. BST·이진 탐색·0/1 배낭 검증.|통과 (C와 Python 분리)|
|06_stack_sortable|N=1..8 전수 확인 및 N=15 개수, 15! 전수 금지.|통과|
|06b_stack_capacity|N=15, 용량 K=1..15별 정렬 가능 순열 수.|통과|
|07_josephus|N=10^18, K=3, 1초 이내. K=2 규칙과 N≤1000 점화식 대조.|통과|
|08_quicksort_exact_average|Lomuto 비교 평균 정확한 분수, N=1..8 검증.|통과|
|09_heap_insert_vs_build|무작위/오름차순 N=100만, 삽입/상향식 비교 횟수.|통과|
|10_tallest_avl|키 1..20, 높이 6, 회전 0.|통과|
|11_nqueen_no_formula|N=1..14 계산, 알려진 일반 닫힌식 여부.|통과|
|11b_search_tree_estimate|주어진 N=8..14 호출·시간으로 N=17을 실행 전에 예측.|부분 통과 (호출수 검증, 원본 for-loop 시간 미실측)|
|12_linear_probing|약 10만 버킷 α=.5,.7,.9,.95, .5/.7에서 오차 ≤.05; 체이닝 비교.|통과 (문서 조건)|
|12b_probing_key_patterns|m=100000,100003, 무작위/연속/100의 배수, 적재율 .9; 성공·실패 탐사 12개.|부분 통과 (사전 예측 일부, 실패탐사 균등 버킷 계산)|
|13_8puzzle_all_states|전 상태 BFS, 방문·거리·대기열 합 ≤1MB(GitHub의 엄격 조건).|통과|
|14_2x2_cube|HTM·QTM, 상태 3674160, 방문과 거리 ≤4MB(큐 제외).|통과|
|15_nqueen_speed|N=17 동일 컴퓨터 기준 10배 이상, N=1..12 대조.|실패 (속도 목표 미달)|
|16_dijkstra_1m|인접 리스트, 배열/최소 힙 Dijkstra, 경로 출력.|부분 통과 (C++/표준 힙, 배열 timeout)|
|17_text_diff|10만 줄, 100MB 이내, 모든 삭제/추가 출력.|부분 통과 (C++ 및 제한된 대형 입력)|

PASS execution은 실행 성공일 뿐 모든 문제 조건 달성과 동일하지 않음.
