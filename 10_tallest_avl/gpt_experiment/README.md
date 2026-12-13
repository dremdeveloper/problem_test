# GPT 실험 · 가장 높은 AVL 트리

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　높이 정의를 고정하고 모든 삽입 단계에서 회전 여부를 확인합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 최소 노드 트리를 만든 뒤 중위 순서로 키를 붙이고 층별로 삽입했습니다. V3는 높이 1~10에서 매 삽입 후 키 순서와 균형을 확인했습니다.

## 원본 기준과 대조

GPT의 20개 키를 원본 check10에 넣어 중복 0개, 회전 0회, 높이 6을 확인했습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
