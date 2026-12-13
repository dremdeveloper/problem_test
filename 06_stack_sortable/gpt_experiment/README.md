# GPT 실험 · 스택 정렬 가능 순열

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　독자가 먼저 231 패턴과 점화식을 설명한 뒤 AI에게 증명 검토를 맡깁니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 최댓값 앞뒤를 나누어 점화식을 세웠습니다. V3는 N=7까지 패턴 판정과 스택 실행을, N=8까지 순열 전수와 경로 계산을 대조했습니다.

## 원본 기준과 대조

GPT의 C 코드에서 N=1~8과 15의 수가 카탈란 수와 일치했습니다. N=15는 9,694,845개입니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
