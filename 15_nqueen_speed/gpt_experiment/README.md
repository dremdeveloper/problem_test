# GPT 실험 · N-Queen 속도 경쟁

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　해의 개수와 탐색량으로 정확성과 최적화를 평가하고 가속 배수는 측정값으로 남깁니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [개정 실행](check/revision_results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

N=1~14와 N=17의 해가 ans15.txt와 일치했습니다. N=17은 해 95,815,104개, 대칭 적용 후 방문 4,276,033,037회입니다. 과거의 두 단계 가속 기준을 재측정한 수치는 아닙니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/15_nqueen_speed/gpt_experiment)
