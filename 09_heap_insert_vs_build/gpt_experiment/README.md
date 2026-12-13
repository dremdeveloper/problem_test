# GPT 실험 · 힙 삽입과 상향식 구축

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　같은 배열로 두 방법을 재고 평균과 최악을 구분합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

오름차순 1만·10만·100만에서 삽입 비교 합과 상향식 비교 합을 재확인했습니다. 100만 개에서 각각 17,951,445회와 1,999,974회입니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/09_heap_insert_vs_build/gpt_experiment)
