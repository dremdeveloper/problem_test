# GPT 실험 · 용량이 정해진 스택

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 이전 안의 실험 기록입니다. [최종 06번](../../06_stack_sortable/)과 구분해 읽어 주세요.

**최종 의견**　06번 증명을 마친 뒤 용량 제한이 점화식에 미치는 영향을 탐구합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 경로의 최대 높이를 K로 제한했습니다. K=1은 1개, K=2는 16,384개, K=15는 9,694,845개였습니다.

## 검증 범위

V3는 N=8까지 각 용량을 순열 전수와 맞췄고 N=10까지 용량이 클수록 개수가 줄지 않음을 확인했습니다.

[코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
