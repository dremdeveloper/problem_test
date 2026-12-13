# GPT 실험 · 부분집합 합 호출 수

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 기존 Claude 실험과 GPT 최초 풀이는 N-Queen을 다룹니다. 최종 문제인 부분집합 합은 아래 GPT 개정 기록과 재검사를 보세요.

**최종 의견**　부분집합 합을 채택하고 정확한 호출 수와 무작위 추정 오차를 따로 평가합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [개정 실행](check/revision_results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

GPT 개정 코드의 호출 수와 해의 수가 ans11.txt 10행과 모두 일치했습니다. N=50, 목표 500은 호출 93,425,834,483,684회, 해 1,821,100,819,805개입니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/11b_search_tree_estimate/gpt_experiment)
