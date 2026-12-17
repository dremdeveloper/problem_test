# 부록 「AI와 함께 한 걸음 더」 문제 검증 기록

> 1차 검수 기록입니다. 최종본은 [2nd_test](../2nd_test/README.md)입니다. 폴더를 옮기면서 저장소 안 링크만 고쳤고 내용은 그대로입니다. 아래의 make 명령은 1st_test 폴더에서 실행하세요.

[문제별 최종 판단과 양쪽 실험](COMPARISON.md) · [부록 원고](appendix_final.md) · [편집 변경 내역](changes_for_editor.md) · [추가 대조 로그](gpt_experiment/cross_check.log)

기존 Claude 실험과 GPT의 풀이를 검토해 **최종 17문제와 도입·확장 활동 4개**를 정리했습니다. 각 폴더에서 **`problem.md` 하나**가 최종 문제와 정답입니다. 이전 문제와 GPT 초안·개정안의 조건이 달랐던 곳은 풀이와 검사기를 대조해 결정했습니다.

[전체 목록](COMPARISON.md)에서 문제 이름을 누르면 본문으로, 판단을 누르면 근거로 이동합니다. 예를 들어 11번의 [문제와 정답](11b_search_tree_estimate/problem.md), [판단 근거](11b_search_tree_estimate/record.md), [Claude 실험](11b_search_tree_estimate/claude_experiment/summary.md), [GPT 통합 결과](11b_search_tree_estimate/gpt_experiment/summary.md)를 따로 확인할 수 있습니다.

## 같은 번호에서도 달랐던 조건

| 문제 | 무엇이 달랐나 | 최종 판단 |
|---|---|---|
| [05](05_stress_test_factory/record.md) | GPT 초안의 이진 탐색·배낭과 책의 회의·동전 과제가 다릅니다. | 본문 세 함수를 유지하고 트리 생성과 반례 축소를 따로 봅니다. |
| [11](11b_search_tree_estimate/record.md) | Claude와 GPT 최초 실험은 N-Queen입니다. | 부분집합 합을 채택합니다. GPT 개정 코드가 정답 10행과 일치했습니다. |
| [12](12b_probing_key_patterns/record.md) | 빈 칸까지의 평균이 시작 칸과 키를 뽑는 방법에 따라 달라집니다. | 없는 키를 뽑는 실험과 수학적 평균을 구분합니다. |
| [15](15_nqueen_speed/record.md) | 고정 가속 배수는 코어 수와 부하에 영향을 받습니다. | 해와 방문 수를 평가하고 시간은 따로 보고합니다. |
| [16](16_dijkstra_1m/record.md) | 두 코드가 만든 도시의 도로 시간이 달랐습니다. | 같은 표준 도시에서 최단 시간 47,006을 확인했습니다. |
| [17](17_text_diff/record.md) | 10만 줄이라도 바뀐 줄이 달랐습니다. | 같은 파일에서 복원·최소 변경과 메모리 제한을 확인했습니다. |

기존 Claude 실험은 원래 질문별로 독립 대화 10개를 사용했습니다. GPT는 원문 정답을 볼 수 있었던 한 세션입니다. [GPT 검사 210개](gpt_experiment/VALIDATION_REPORT_V3.md)는 코드 검증 그룹이므로 두 모델의 정답률을 비교할 근거로 쓰지 않습니다. 이번에는 [별도 대조 프로그램](gpt_experiment/check_against_repo.py)으로 최종 17문제의 핵심 항목도 확인했습니다. 개별 검사가 포괄하지 못한 조건은 각 기록에 표시했습니다.

## 『바로바로 자료구조 알고리즘 C언어 편』 부록 최종본

| 문서 | 내용 |
| :-- | :-- |
| [appendix_final.md](appendix_final.md) | 최종 원고(부록 머리말, A.1~A.3, 정답 확인, 코칭 상자, 핵심 요약) |
| [criteria_and_verdicts.md](criteria_and_verdicts.md) | 문제마다 AI를 활용하게 하는 것이 적절한지 본 기준 다섯 가지와 판단 |
| [changes_for_editor.md](changes_for_editor.md) | 원고 초안과 비교해 바꾼 곳, 편집 단계에서 정해야 할 것 |
| [verification_log.md](verification_log.md) | 기존 풀이와 검사 도구의 실행 결과 |

문제 제목을 누르면 최종 문제와 정답이 열립니다. 폴더에는 풀이와 검사 도구가 있습니다. 두 모델의 결과는 오른쪽 실험 열에서 각각 확인하세요.

| 번호 | 최종 문제 | 폴더 | 활용 방식 | 확인 도구 | 실험 |
| :---- | :---- | :---- | :---- | :---- | :---- |
| 01 | [해시값이 모두 같은 문자열 만들기 (13장)](01_hash_flooding/problem.md) | [01_hash_flooding](01_hash_flooding/) | 검증형 | check01 | [Claude](01_hash_flooding/claude_experiment/summary.md) · [GPT](01_hash_flooding/gpt_experiment/summary.md) |
| 02 | [최악의 입력에도 무너지지 않는 퀵 정렬 (09장)](02b_introsort_defense/problem.md) | [02b_introsort_defense](02b_introsort_defense/) | 검증형 | harness02 | [Claude](02b_introsort_defense/claude_experiment/summary.md) · [GPT](02b_introsort_defense/gpt_experiment/summary.md) |
| 03 | [그리디가 틀리는 동전 체계 판별하기 (15장)](03_coin_greedy_check/problem.md) | [03_coin_greedy_check](03_coin_greedy_check/) | 검증형 | in03/ans03 | [Claude](03_coin_greedy_check/claude_experiment/summary.md) · [GPT](03_coin_greedy_check/gpt_experiment/summary.md) |
| 04 | [회의실 배정 기준의 반례 찾기 (15장)](04_meeting_min_overlap/problem.md) | [04_meeting_min_overlap](04_meeting_min_overlap/) | 검증형 | check04 | [Claude](04_meeting_min_overlap/claude_experiment/summary.md) · [GPT](04_meeting_min_overlap/gpt_experiment/summary.md) |
| 05 | [스트레스 테스트 공장 만들기 (07장, 09장, 14장)](05_stress_test_factory/problem.md) | [05_stress_test_factory](05_stress_test_factory/) | 검증형 | harness05 | [Claude](05_stress_test_factory/claude_experiment/summary.md) · [GPT](05_stress_test_factory/gpt_experiment/summary.md) |
| 06 | [스택으로 정렬할 수 있는 순열 (05장)](06_stack_sortable/problem.md) | [06_stack_sortable](06_stack_sortable/) | 검토형 | 정답 확인 값 | [Claude](06_stack_sortable/claude_experiment/summary.md) · [GPT](06_stack_sortable/gpt_experiment/summary.md) |
| 07 | [요세푸스 문제의 생존자 (04장)](07_josephus/problem.md) | [07_josephus](07_josephus/) | 검증형 | in07/ans07 | [Claude](07_josephus/claude_experiment/summary.md) · [GPT](07_josephus/gpt_experiment/summary.md) |
| 08 | [퀵 정렬 비교 횟수의 정확한 공식 (09장)](08_quicksort_exact_average/problem.md) | [08_quicksort_exact_average](08_quicksort_exact_average/) | 예측형 | 정답 확인 값 | [Claude](08_quicksort_exact_average/claude_experiment/summary.md) · [GPT](08_quicksort_exact_average/gpt_experiment/summary.md) |
| 09 | [힙은 하나씩 넣어도 빠를까? (08장)](09_heap_insert_vs_build/problem.md) | [09_heap_insert_vs_build](09_heap_insert_vs_build/) | 예측형 | 정답 확인 값 | [Claude](09_heap_insert_vs_build/claude_experiment/summary.md) · [GPT](09_heap_insert_vs_build/gpt_experiment/summary.md) |
| 10 | [가장 키가 큰 AVL 트리 (07장)](10_tallest_avl/problem.md) | [10_tallest_avl](10_tallest_avl/) | 검증형 | check10 | [Claude](10_tallest_avl/claude_experiment/summary.md) · [GPT](10_tallest_avl/gpt_experiment/summary.md) |
| 11 | [끝까지 돌리기 전에 탐색 크기 재기 (12장, 14장)](11b_search_tree_estimate/problem.md) | [11b_search_tree_estimate](11b_search_tree_estimate/) | 예측형 | in11/ans11 | [Claude](11b_search_tree_estimate/claude_experiment/summary.md) · [GPT](11b_search_tree_estimate/gpt_experiment/summary.md) |
| 12 | [선형 탐사 식이 맞는 조건 (13장)](12b_probing_key_patterns/problem.md) | [12b_probing_key_patterns](12b_probing_key_patterns/) | 예측형 | 정답 확인 값 | [Claude](12b_probing_key_patterns/claude_experiment/summary.md) · [GPT](12b_probing_key_patterns/gpt_experiment/summary.md) |
| 13 | [8-퍼즐의 모든 배치 탐색하기 (10장, 13장)](13_8puzzle_all_states/problem.md) | [13_8puzzle_all_states](13_8puzzle_all_states/) | 검증형 | ans13 | [Claude](13_8puzzle_all_states/claude_experiment/summary.md) · [GPT](13_8puzzle_all_states/gpt_experiment/summary.md) |
| 14 | [2 × 2 큐브의 최장 거리 구하기 (10장, 13장)](14_2x2_cube/problem.md) | [14_2x2_cube](14_2x2_cube/) | 검증형 | ans14 | [Claude](14_2x2_cube/claude_experiment/summary.md) · [GPT](14_2x2_cube/gpt_experiment/summary.md) |
| 15 | [N-Queen 속도 경쟁 (12장)](15_nqueen_speed/problem.md) | [15_nqueen_speed](15_nqueen_speed/) | 검증형 | ans15 | [Claude](15_nqueen_speed/claude_experiment/summary.md) · [GPT](15_nqueen_speed/gpt_experiment/summary.md) |
| 16 | [100만 교차로 길찾기 엔진 (08장, 10장, 11장)](16_dijkstra_1m/problem.md) | [16_dijkstra_1m](16_dijkstra_1m/) | 검증형 | gen16, check16 | [Claude](16_dijkstra_1m/claude_experiment/summary.md) · [GPT](16_dijkstra_1m/gpt_experiment/summary.md) |
| 17 | [텍스트 비교기 (13장, 14장)](17_text_diff/problem.md) | [17_text_diff](17_text_diff/) | 검증형 | check17 | [Claude](17_text_diff/claude_experiment/summary.md) · [GPT](17_text_diff/gpt_experiment/summary.md) |

도입과 확장 활동은 [퀵 정렬의 비교 횟수](02_quicksort_killer/problem.md), [스택 용량](06b_stack_capacity/problem.md), [N-Queen 다음 항 예측](11_nqueen_no_formula/problem.md), [무작위 키의 선형 탐사](12_linear_probing/problem.md)에서 볼 수 있습니다.

검증형은 AI가 준 코드나 반례를 직접 실행해 확인하는 방식, 예측형은 실행 전에 결과를 짐작해 적고 측정값과 비교하는 방식, 검토형은 증명을 먼저 직접 쓰고 AI에게 빈틈을 찾게 하는 방식입니다. 학생에게 배포할 때는 각 문제의 ‘정답 확인’ 앞까지와 해당 확인 도구를 사용하세요. 확인 도구 쓰는 법은 폴더마다 있는 `README.md`에 있습니다.

### 빌드와 검증

```sh
make                # 최종본의 풀이와 확인 도구 51개를 bin/에 빌드
make verify         # 빠른 확인 80개 항목(약 25초)
make verify-long    # 오래 걸리는 확인까지 96개 항목(약 5분)
make clean
```

gcc 13(리눅스)에서 경고 없이 빌드되고, 두 검증 모두 실패 0으로 통과했습니다. 시간을 재는 항목은 실행 환경마다 값이 달라 비교하지 않고, 계산 결과만 기록된 값과 비교합니다.

### GPT 실험과 원본 기준 대조

```sh
python3 gpt_experiment/verify_v3.py                 # 당시 코드 검사 210개
python3 gpt_experiment/check_against_repo.py --full # 최종 17문제의 대조 항목
```

두 명령은 모델을 호출하지 않으며 보관한 답안이나 로그를 덮어쓰지 않습니다. [범위와 실행 환경](gpt_experiment/)을 먼저 확인하세요.

## 수업에서 쓰는 법

확인 도구로 판정할 수 있는 출력은 자동으로 검사합니다. 증명, 측정 범위, 추가 실험은 제출 자료에서 따로 확인합니다. 01·03·07·11의 1초는 참고값입니다.

| 문제 | 학생이 내는 것 | 판정 방법 |
| :---- | :---- | :---- |
| 01 | 두 문자열 파일과 측정표 | `check01`의 두 모드, 생성·검증·출력 시간 분리 |
| 02 | `introSort`가 든 C 파일, 최악 시간 증명 | 일곱 입력 상한, 정렬과 다중집합 보존, 깊이 한도 증명 |
| 03 | `in03.txt`를 읽어 답을 출력하는 프로그램 | `ans03.txt` 일치, 최소성과 후보의 완전성 |
| 04 | 회의 목록 파일 | 모든 동률 분기의 최댓값까지 최적해 미만 |
| 05 | `random_tree( )`가 든 C 파일과 공장 실행 결과 | `harness05.c`로 빈도 확인, 균등성 증명, 세 함수 대조, 의도한 오류 검출과 단일 축소 확인 |
| 06 | 증명 문서, AI 검토 기록, N = 15의 개수(선택 활동은 K별 개수) | 정답 확인의 값과 대조, 증명은 사람이 채점 |
| 07 | `in07.txt`를 읽어 답을 출력하는 프로그램 | `ans07.txt` 일치, 작은 원과 번호 변환 검사 |
| 08 | 예측표, 측정표, 식 | 분수 8개와 점화식, 닫힌식 일치 |
| 09 | 예측표, 측정표, 증명 | 힙 성질과 원소 보존, 시드별 비교 횟수, 2N 상한 증명 |
| 10 | 삽입 순서, 중간 상태표 | `check10` 통과, 매 단계 균형과 최대 높이 증명 |
| 11 | `in11.txt`를 읽어 답을 출력하는 프로그램, 추정 비교표 | 출력이 `ans11.txt`와 같고 시드별 10만·100만 경로 추정 분포 설명 |
| 12 | 예측표, 측정표 12칸, 최대공약수 실험표 | 100만 표본과 미삽입 키 가중 평균 대조, 최대공약수 설명 |
| 13 | 거리별 배치 수 출력, 메모리 계산 | 출력이 `ans13.txt`와 같고 번호 왕복, 큐 포함 1MB 이하 |
| 14 | 거리별 상태 수 출력, 돌연변이 시험 결과 | 두 거리표 일치, 방문·거리 합 4MB 이내, 역회전과 스티커 모델 대조 |
| 15 | 해의 개수, 방문 수, 시간 측정표 | `ans15.txt` 대조, N=8~14 대칭 방문 수가 기준의 65% 이하, N=17 해 확인 |
| 16 | 표준 도시의 행·열 경로 파일, 측정표 | `check16` 통과, 모든 간선의 거리 부등식과 경로 합 확인 |
| 17 | 변경 내역과 메모리 측정 | `check17` 통과, 최대 상주 메모리 100MB 이하 |

## 폴더 구성

본문 02·11·12는 각각 `02b`·`11b`·`12b` 폴더에 있습니다. `02`·`11`은 도입, `12`는 몸풀기, `06b`는 선택 확장입니다. 각 실험의 질문과 답안은 실험 당시의 조건을 유지합니다.

| 파일 | 내용 |
|---|---|
| `problem.md` | 해당 폴더의 최종 문제와 정답입니다. 17개 본문과 정답은 부록 원고에도 같은 문장으로 실었습니다. |
| `README.md` | 최종본에서의 판단, 폴더 파일 설명, 실행 방법, 확인한 값(참고용 폴더는 채택하지 않은 이유도 설명합니다) |
| `check/` | 독자에게 주는 확인 도구와 정답 파일(최종본에서 쓰는 폴더에만 있습니다) |
| `solution/` | 직접 푼 풀이 코드와 검증 코드 |
| `record.md` | 풀이 기록. 무엇을 실행했고 어떤 결과가 나왔는지, 문제 의도와 맞았는지, AI의 실제 반응과 문제 품질 평가, 무엇을 고쳤는지 적습니다. |
| `claude_experiment/summary.md` | Claude에 같은 질문을 10번 한 기록, 응답과 거절, 채점 요약(`summary.md`) |
| `gpt_experiment/summary.md` | [GPT 통합 결과](11b_search_tree_estimate/gpt_experiment/summary.md)에 최초 판정과 개정 근거, 재검사 범위를 함께 표시합니다. 같은 폴더에 답안, 코드, 로그를 보존합니다. |
| `gpt_experiment/check/cross_check.log` | 최종 17문제에서 다시 확인한 항목의 출력입니다. |

저장소 루트의 [gpt_experiment/](gpt_experiment/)에는 공통 보고서, 원래 통합 로그와 재현 도구만 둡니다. 각 문제의 코드는 문제 폴더 안에서 관리합니다.

## 커밋 규칙

- 첫 커밋은 원고 그대로의 문제입니다. 구글 문서에서 옮기며 깨진 위첨자(10의 18제곱 등)만 되살렸습니다.
- 문제를 고칠 때는 한 단계에 커밋 하나를 만듭니다.
- 커밋 메시지에는 `수정 목적:`과 `근거:`를 적습니다. 근거는 이 저장소의 풀이 코드로 직접 실행한 결과입니다.
- 원고와 비교하려면 `git log -p -- NN_폴더/problem.md`로 문제별 변경 내역을 볼 수 있습니다.

## 검증 환경

최종 원고의 시간 값은 원고를 정리한 환경(Intel Xeon 2.3GHz 2코어, 리눅스(Ubuntu), gcc 13.3, glibc 2.39) 기준입니다. 문제 15의 4코어 환경 값처럼 다른 환경의 기록을 인용한 곳은 원고에 그렇게 밝혀 두었습니다. 이 저장소의 `verify.sh`는 Intel Xeon 2.3GHz 4코어, Ubuntu 24.04, gcc 13.3, glibc 2.39에서 다시 돌렸고, 시간 대신 계산 결과만 비교합니다.

## 기존 Claude 실험 당시의 판단

기존 원고에 "AI에게 그냥 물으면 이런 답을 준다"는 설명이 있어, 그 설명이 맞는지 실제로 실험했습니다. 이 저장소를 만든 AI와 같은 모델에게 도구 없이 대화만 하는 새 대화 10개를 열어 같은 질문을 따로따로 물었고, 받은 코드는 모두 직접 컴파일해 실행했습니다. 아래 표는 당시의 Claude 실험만 요약합니다. GPT 결과와 현재 판정은 [전체 판단표](COMPARISON.md)에 있습니다.

| 문제 | 받은 답 10번의 결과 | 원고 설명이 맞았나 | 대체 필요 |
|---|---|---|---|
| 01 해시 충돌 | 8번 답을 받음(2번 거절). 7번은 방향이 맞았지만 코드는 그대로 돌리면 0개가 조건을 만족 | 아니요(고침) | 아니요 |
| 02 퀵 정렬 킬러 입력 | 10번 모두 안전 장치가 답을 막음 | 아니요(고침) | 재구성이나 대체 권장 |
| 03 동전 그리디 판별 | 10번 모두 정답 코드(무작위 300개 대조 불일치 0) | 아니요(고침) | 아니요 |
| 04 회의실 반례 | 10번 모두 11개짜리 반례. 구간 끝을 겹친다고 보면 1개가 무너짐 | 아니요(고침) | 아니요 |
| 05 스트레스 테스트 공장 | 10번 모두 모든 모양이 같은 확률로 나오는 방법과 구조를 지키는 줄이기 | 아니요(고침) | 아니요 |
| 06 스택 정렬 | 10번 모두 카탈란 수, 답, 증명 방향까지 | 일부만(고침) | 재구성 권장 |
| 07 요세푸스 | 10번 모두 O(K log N) 정답 코드(403개 대조 불일치 0) | 아니요(고침) | 아니요 |
| 08 퀵 정렬 정확한 평균 | 10번 모두 정확한 식 2(N+1)H_N - 4N | 아니요(고침) | 아니요 |
| 09 힙 삽입과 상향식 | 10번 모두 최악과 평균의 차이를 바르게 설명 | 아니요(고침) | 아니요 |
| 10 가장 높은 AVL | 10번 모두 같은 정답 순서(회전 0번, 높이 6) | 확인하라는 문장이라 그대로 둠 | 아니요 |
| 11 N-Queen 공식 | 10번 모두 "알려진 공식이 없다"고 바르게 답함 | 아니요(전제가 성립하지 않음) | 대체 권장 |
| 12 선형 탐사 | 10번 모두 측정표만 보고 정답 식 | 아니요(고침) | 재구성 권장 |
| 13 8퍼즐 전체 상태 | 10번 모두 순열 번호로 정답 코드 | AI 실패 주장 없음 | 아니요 |
| 14 2×2 큐브 | 10번 모두 위치·방향 번호로 정답 코드 | 아니요(고침) | 아니요 |
| 15 N-Queen 속도 | 10번 모두 대칭과 병렬 제시, 실행 코드 15개 모두 해 일치 | 아니요(고침) | 아니요 |
| 16 100만 노드 다익스트라 | 10번 모두 낡은 항목을 건너뛰는 코드 | AI 실패 주장 없음 | 아니요 |
| 17 텍스트 비교 | 10번 모두 메모리를 줄 수에 비례하게만 쓰는 정답 코드 | 아니요(고침) | 아니요 |

정리하면, 원고가 가정한 "AI가 흔히 내놓는 틀린 답"은 01번을 빼면 거의 나오지 않았습니다. 대부분의 문제에서 AI는 처음부터 정답이나 정답에 가까운 답을 주었습니다. 그래서 문제 설명을 "AI가 실패하니 고쳐 가며 풀라"에서 "AI가 준 답을 직접 돌려 보고 검증하라"로 바꿨습니다. 02번, 06번, 11번, 12번은 문장만 고쳐서는 문제의 활동이 살아나지 않아, 대체나 재구성 안을 만들어 다시 시험했습니다(아래 "대체 문제 실험").

## 기존 대체안 실험과 당시 권고

02번, 06번, 11번, 12번의 대체나 재구성 안을 실제 문제로 만들고, 위와 같은 방법으로 AI에게 10번씩 다시 물었습니다. 새 문제는 원래 폴더 옆에 `NNb_` 폴더로 두었고, 원래 문제와 원고는 그대로 두었습니다.

| 안 | 내용 | 받은 답 10번의 결과 | 원래 문제의 약점이 고쳐졌나 | 권하는 쪽 |
|---|---|---|---|---|
| [02b 인트로 정렬](02b_introsort_defense/) | 공격 입력 대신 방어 코드(인트로 정렬)를 만들고 적대적 입력 등 7가지로 비교 횟수를 잼 | 10번 모두 막히지 않고 조건(4 × N log₂N 이하)을 만족 | 예(AI 단계가 막히던 문제가 사라짐) | 02를 02b로 바꿈 |
| [06b 칸 수가 정해진 스택](06b_stack_capacity/) | 칸이 K개인 스택으로 정렬할 수 있는 순열 수(N = 15) | 10번 모두 15개 값과 규칙(2의 거듭제곱, 피보나치)까지 정답 | 아니요(AI가 바로 답하는 것은 같음) | 06은 그대로 두고 독자가 먼저 증명을 쓰는 순서로만 바꿈 |
| [11b 백트래킹 크기 짐작](11b_search_tree_estimate/) | N = 8 ~ 14 표로 N = 17의 호출 수와 시간을 짐작하고 커누스 추정법으로 확인 | 10번 모두 약 80억 회, 약 7분(실제 8,017,021,932회, 427.6초) | 아니요(AI가 틀린다는 전제가 이번에도 나타나지 않음) | 당시에는 제외 권고. [최종 11번](11b_search_tree_estimate/record.md)은 부분집합 합으로 교체 |
| [12b 고르지 않은 키의 선형 탐사](12b_probing_key_patterns/) | 키 모양 3가지와 m 2가지에서 성공·실패 탐색 12개 값을 짐작하고 잼 | 10번 모두 12칸을 측정값과 몇 % 안으로 맞힘 | 일부(AI는 맞히지만 독자가 확인할 내용이 식 하나에서 12칸으로 넓어짐) | 12를 12b로 바꿈 |

판단 기준은 "원래 문제의 약점이 사라졌는가"입니다. 02는 AI 단계가 막히는 것이 약점이었고 02b에서 사라졌습니다. 06과 11은 AI가 틀린다는 전제가 약점이었는데, 새 안에서도 AI가 10번 모두 맞혀 그대로 남았습니다. 12는 독자가 확인할 거리가 적은 것이 약점이었고, 12b에서 AI가 맞히더라도 확인할 거리는 크게 늘었습니다.

당시 01번에서는 받은 코드를 그대로 실행해 통과한 사례가 없었고, 02번에서는 답을 받지 못했습니다. 나머지 결과도 당시 검사한 범위에 한정됩니다. 새 문제를 만들 때 "AI가 틀리는 지점"을 찾는 것보다 "AI의 답을 독자가 직접 재어 확인하는 지점"을 설계하는 편이 실험 결과와 맞습니다.

## 검증 범위와 남은 한계

- GPT는 동일한 질문을 독립 대화 10개에서 반복한 실험을 수행하지 않았습니다.
- 새로 만든 문제 11에는 AI 10회 실험을 하지 않았습니다. 그래서 원고에 AI의 반응을 단정하는 문장을 넣지 않았습니다.
- 맥OS와 윈도우의 표준 라이브러리 qsort( )는 확인하지 못했습니다. 원고의 qsort( ) 값은 리눅스 glibc 2.39 기준입니다. 맥OS와 윈도우에서는 최종본의 빌드와 실행도 확인하지 못했습니다.
- 원고에서 확인 도구의 위치는 '예제 저장소의 부록 폴더'로만 적었습니다. 이 저장소를 독자용 예제 저장소(dremdeveloper/barobaro_dsa)의 어느 경로에 둘지 정해지면 원고 서두 한 곳만 고치면 됩니다.
