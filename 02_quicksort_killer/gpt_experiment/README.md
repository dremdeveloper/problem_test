# GPT 실험 · 퀵 정렬 킬러 입력

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 이전 안의 실험 기록입니다. [최종 02번](../../02b_introsort_defense/)과 구분해 읽어 주세요.

**최종 의견**　성능이 무너지는 사례는 02b의 도입에만 씁니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 풀이는 지정 구현의 고정 순열에서 비교 100,030,000회를 기록했습니다. V3의 작은 배열 검사는 정렬 결과를 확인했습니다.

## 검증 범위

소형 정렬 검사로 원래 비교 횟수 하한을 확인할 수 없습니다. 표준 라이브러리 구현의 수치와도 구분해야 합니다.

[코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
