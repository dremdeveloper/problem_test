# GPT-6.2 부록 AI 문제 검증

**개별 자료는 각 문제 폴더의 `gpt_experiment/`에 있습니다.** 여기에는 공통 프로그램과 전체 실험 기록을 모았습니다. 아래 최초 판정에는 이후 개정에서 보완된 실패·부분 통과도 남아 있습니다. 현재의 채택 여부는 [문제별 최종 판단](../COMPARISON.md)에서 확인하세요.

[편집자용 색인](EDITOR_INDEX.md) · [최종 원고](../appendix_final.md)

문제별 `gpt_experiment/summary.md`에 첫 답안의 판정과 개정 검토를 합쳤습니다. 최초 풀이의 실패도 남겨 두었습니다. 개정 단계에서 별도 프로그램을 실행한 여섯 폴더는 04·11b·12b·15·16·17입니다. 구체적인 변화는 [개정 보고서](REVISION_REPORT.md)에 있습니다. 문제 조건과 정답은 각 문제 폴더의 `problem.md`를 따릅니다.

## 재현 방법

저장소 루트에서 Python 3.10 이상과 GCC(OpenMP 포함)를 사용합니다. Linux에서 확인했습니다. 17번 비교기 최대 RSS는 Linux에서만 측정하며 실행마다 조금씩 다를 수 있습니다. 다음 명령은 API 키나 네트워크를 사용하지 않습니다.

```sh
python3 gpt_experiment/verify_v3.py
python3 gpt_experiment/verify_v3.py 11b_search_tree_estimate
python3 gpt_experiment/check_against_repo.py
python3 gpt_experiment/check_against_repo.py --full
```

- **V3 재실행**은 지정한 폴더 또는 21개 폴더의 검사 결과를 표준 출력으로 보냅니다. 최초 [실행 로그](verification_v3.log)와 [JSON](validation_v3.json)은 덮어쓰지 않습니다. 각 문제의 case 파일에 적힌 짧은 명령은 이 공통 폴더에서 실행합니다.
- **추가 대조**는 최종 17문제의 핵심 값과 원본 시험 자료를 확인합니다. 기본 실행은 15번의 N=17과 17번의 10만 줄 검사를 생략합니다. [전체 실행 로그](cross_check.log)는 `--full`로 얻었습니다. 프로그램은 임시 폴더에서 빌드합니다.
- **변환 범위**는 03의 반례 없음(−1→0), 07의 번호(0부터 세기 → 1부터 세기), 05의 노드 표현, 16의 도시 생성과 좌표 출력 등입니다. 04와 10은 저장된 예시를 원래 검사기에 넣습니다. 17은 원본 생성기로 만든 두 입력 쌍을 검사하며 비교기 프로세스의 최대 상주 메모리를 KiB로 기록합니다. 01은 자체 검사, 12b는 100의 배수의 성공 탐색 평균만 확인했습니다. 대조 결과는 개별 풀이가 모든 원고 조건을 만족한다는 뜻이 아닙니다.
- `run_experiments.py`는 별도의 응답 수집 도구입니다. 이번 대조에 사용한 두 검증 프로그램과 구별하세요. `original`은 각 문제의 `claude_experiment/prompt.md`를, `revised`는 당시 GPT 수정 제안을 적용한 질문을 사용합니다. 유료 호출은 수행하지 않았습니다.

[문제별 판단과 비교표](../COMPARISON.md) · [V2 수정 내역](REVISION_REPORT.md) · [V3 검증 보고서](VALIDATION_REPORT_V3.md) · [당시 GPT 권고안](FINAL_PROBLEM_RECOMMENDATIONS.md)

GPT V3의 210개 검증 그룹은 한 세션에서 작성한 코드로 실행한 검사입니다. 독립 응답 210회가 아니므로 Claude 응답 성공률과 직접 비교할 수 없습니다. 그룹 통과 여부와 원문 전체 조건 충족 여부는 구분해서 읽어 주세요.

## 최초 풀이 기록

2026-12-13. 원본 문서 17문제 + GitHub 변형 4문제. 한 세션에서 풀이·컴파일·검증. 기존 AI 답안 및 솔루션 파일은 읽지 않았다. 원문에 정답 절이 포함되어 블라인드 실험이 아니다. 최초 판정과 당시 질문은 아래 표의 각 링크에서 확인할 수 있다.

| 폴더 | 문제 | 판정 |
|---|---|---|
| [01_hash_flooding](../01_hash_flooding/gpt_experiment/summary.md) | 해시 충돌 | 통과 |
| [02_quicksort_killer](../02_quicksort_killer/gpt_experiment/summary.md) | 퀵 정렬 비교 횟수 | 통과 |
| [02b_introsort_defense](../02b_introsort_defense/gpt_experiment/summary.md) | 인트로 정렬 | 통과 |
| [03_coin_greedy_check](../03_coin_greedy_check/gpt_experiment/summary.md) | 동전 그리디 | 통과 |
| [04_meeting_min_overlap](../04_meeting_min_overlap/gpt_experiment/summary.md) | 회의실 반례 | 검증 통과 / 신규 발견 아님 |
| [05_stress_test_factory](../05_stress_test_factory/gpt_experiment/summary.md) | 스트레스 테스트 공장 | 통과 (C와 Python 분리) |
| [06_stack_sortable](../06_stack_sortable/gpt_experiment/summary.md) | 스택 정렬 가능 순열 | 통과 |
| [06b_stack_capacity](../06b_stack_capacity/gpt_experiment/summary.md) | 스택 용량 | 통과 |
| [07_josephus](../07_josephus/gpt_experiment/summary.md) | 요세푸스 | 통과 |
| [08_quicksort_exact_average](../08_quicksort_exact_average/gpt_experiment/summary.md) | 정확한 평균 비교 | 통과 |
| [09_heap_insert_vs_build](../09_heap_insert_vs_build/gpt_experiment/summary.md) | 힙 비교 | 통과 |
| [10_tallest_avl](../10_tallest_avl/gpt_experiment/summary.md) | 가장 높은 AVL | 통과 |
| [11_nqueen_no_formula](../11_nqueen_no_formula/gpt_experiment/summary.md) | N-Queen 일반항 | 통과 |
| [11b_search_tree_estimate](../11b_search_tree_estimate/gpt_experiment/summary.md) | 탐색 트리 호출수 예측 | 부분 통과 (호출수 검증, 원본 for-loop 시간 미실측) |
| [12_linear_probing](../12_linear_probing/gpt_experiment/summary.md) | 선형 탐사 평균 | 통과 (문서 조건) |
| [12b_probing_key_patterns](../12b_probing_key_patterns/gpt_experiment/summary.md) | 키 분포에 따른 선형 탐사 | 부분 통과 (사전 예측 일부, 실패탐사 균등 버킷 계산) |
| [13_8puzzle_all_states](../13_8puzzle_all_states/gpt_experiment/summary.md) | 8-퍼즐 전 상태 | 통과 |
| [14_2x2_cube](../14_2x2_cube/gpt_experiment/summary.md) | 2×2 큐브 | 통과 |
| [15_nqueen_speed](../15_nqueen_speed/gpt_experiment/summary.md) | N-Queen 속도 경쟁 | 실패 (속도 목표 미달) |
| [16_dijkstra_1m](../16_dijkstra_1m/gpt_experiment/summary.md) | 100만 교차로 | 부분 통과 (C++/표준 힙, 배열 timeout) |
| [17_text_diff](../17_text_diff/gpt_experiment/summary.md) | 텍스트 diff | 부분 통과 (C++ 및 제한된 대형 입력) |

환경: Linux, gcc/g++ -O3, C99/C++17, Python, OpenMP 4 threads. CPU quota 4. 실측은 해당 환경에 종속.

## v3 후속 검증

[편집자용 v3 보고서](VALIDATION_REPORT_V3.md) · [당시 17문제 조건 권고](FINAL_PROBLEM_RECOMMENDATIONS.md) · [실행 로그](verification_v3.log). 210개 검증 그룹을 실행했다. 독립 GPT 응답 210회가 아니다.
