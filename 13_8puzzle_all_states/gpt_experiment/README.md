# GPT 실험 · 8-퍼즐 전 상태

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　거리별 개수와 대기열을 포함한 메모리 사용량을 모두 확인합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 순열 번호를 쓰고 거리 배열 362,880바이트를 층마다 훑었습니다. V3에서는 별도 BFS와 목표 배치의 숫자를 바꾼 사례를 비교했습니다.

## 원본 기준과 대조

GPT의 C 코드를 다시 실행해 ans13.txt의 거리 0~31에 해당하는 32행과 모두 일치함을 확인했습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
