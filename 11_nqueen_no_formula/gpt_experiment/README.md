# GPT 실험 · N-Queen 일반항

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 이전 안의 실험 기록입니다. [최종 11번](../../11b_search_tree_estimate/)과 구분해 읽어 주세요.

**최종 의견**　공식의 존재 여부를 맞히는 문제는 빼고 15번의 도입 자료로 씁니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT도 N=14까지 세어 365,596개를 확인했고 유한한 표로 공식의 부재를 증명할 수 없다고 지적했습니다.

## 검증 범위

V3는 N=1~10에서 두 가지 탐색 구현을 대조했습니다. 이 결과로 일반항에 관한 주장을 검증할 수는 없습니다.

[코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
