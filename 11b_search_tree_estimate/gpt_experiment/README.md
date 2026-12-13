# GPT 실험 · 부분집합 합 호출 수

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 기존 Claude 실험과 GPT 최초 풀이는 N-Queen을 다룹니다. 최종 문제인 부분집합 합은 아래 GPT 개정 기록과 재검사를 보세요.

**최종 의견**　부분집합 합을 채택하고 정확한 호출 수와 무작위 추정 오차를 따로 평가합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **부분 통과 (호출수 검증, 원본 for-loop 시간 미실측)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 기록도 N-Queen입니다. 부분집합 합은 V2부터 다룹니다. N=36, 목표 250의 경로 100만 개 추정은 시드 10개에 따라 실제 값의 10.542%에서 422.005%까지 달랐습니다.

## 원본 기준과 대조

GPT 개정 코드의 호출 수와 해의 수가 ans11.txt 10행과 모두 일치했습니다. N=50, 목표 500은 호출 93,425,834,483,684회, 해 1,821,100,819,805개입니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
