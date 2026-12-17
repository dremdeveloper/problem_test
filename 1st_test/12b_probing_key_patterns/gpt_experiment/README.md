# GPT 실험 · 선형 탐사와 키 분포

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　같은 적재율에서 키 분포를 바꾸고 실패 탐색의 표본을 명시합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [개정 실행](check/revision_results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

100의 배수에서 성공 탐색 평균은 m=100,000일 때 45.50, m=100,003일 때 1.00으로 일치했습니다. 기존의 실패 탐색 100만 표본과 이론 평균은 같은 수치가 될 필요가 없습니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/12b_probing_key_patterns/gpt_experiment)
