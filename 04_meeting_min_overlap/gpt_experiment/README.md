# GPT 실험 · 회의실 배정 반례

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　반열린 구간과 모든 동률 선택을 기준으로 반례를 판정합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **검증 통과 / 신규 발견 아님**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 풀이는 정답에 있는 중복 회의를 재검산했습니다. 개정 실험은 같은 구조에서 11개 구간을 서로 다르게 만들었습니다. 새 반례를 독립적으로 발견한 실험은 아닙니다.

## 원본 기준과 대조

개정 예시 10종을 원본 check04에 넣었습니다. 모두 최적해는 4개이고 동률을 어떻게 풀어도 그리디는 3개였습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
