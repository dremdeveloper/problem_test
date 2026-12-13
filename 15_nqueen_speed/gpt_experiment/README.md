# GPT 실험 · N-Queen 속도 경쟁

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　해의 개수와 탐색량으로 정확성과 최적화를 평가하고 가속 배수는 측정값으로 남깁니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **실패 (속도 목표 미달)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 결과 5.802배는 초안의 10배에는 미달했습니다. V2의 N=14 반복에서는 스레드 2개가 오히려 느린 회차도 있었습니다. V3는 N=5~14에서 스레드 수를 바꿔 해와 대칭 탐색량을 대조했습니다.

## 원본 기준과 대조

N=1~14와 N=17의 해가 ans15.txt와 일치했습니다. N=17은 해 95,815,104개, 대칭 적용 후 방문 4,276,033,037회입니다. 과거의 두 단계 가속 기준을 재측정한 수치는 아닙니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
