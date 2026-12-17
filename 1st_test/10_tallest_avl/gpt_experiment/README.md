# GPT 실험 · 가장 높은 AVL 트리

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　높이 정의를 고정하고 모든 삽입 단계에서 회전 여부를 확인합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

GPT의 20개 키를 원본 check10에 넣어 중복 0개, 회전 0회, 높이 6을 확인했습니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/10_tallest_avl/gpt_experiment)
