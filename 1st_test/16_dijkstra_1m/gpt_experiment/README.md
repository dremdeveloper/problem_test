# GPT 실험 · 100만 교차로

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　같은 도시의 최단 경로를 채점하고 배열 방식의 시간 초과는 따로 기록합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [개정 실행](check/revision_results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

GPT의 힙 풀이에 원본 city16.h의 도로를 공급하고 경로를 행·열로 변환했습니다. check16이 최단 시간 47,006, 교차로 2,095개를 확인했습니다. 배열의 대형 실행을 완료한 결과는 아닙니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/16_dijkstra_1m/gpt_experiment)
