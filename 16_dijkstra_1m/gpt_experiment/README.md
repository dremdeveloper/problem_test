# GPT 실험 · 100만 교차로

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　같은 도시의 최단 경로를 채점하고 배열 방식의 시간 초과는 따로 기록합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **부분 통과 (C++/표준 힙, 배열 timeout)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 C++ 구현의 거리는 46,679였습니다. 개정 C 코드가 시드 2026으로 생성한 도시의 거리는 47,268이었고 100만 정점의 배열 탐색은 2초 제한에서 중단됐습니다.

## 원본 기준과 대조

GPT의 힙 풀이에 원본 city16.h의 도로를 공급하고 경로를 행·열로 변환했습니다. check16이 최단 시간 47,006, 교차로 2,095개를 확인했습니다. 배열의 대형 실행을 완료한 결과는 아닙니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
