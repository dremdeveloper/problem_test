# GPT 실험 · 인트로 정렬

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　지정 입력의 비교 횟수와 일반적인 최악 시간 보장을 따로 평가합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 깊이 제한에 닿으면 힙 정렬로 전환했습니다. V3는 비교자 방향, 중복 키, 빈 배열을 포함한 경계 조건과 원소 보존을 점검했습니다.

## 원본 기준과 대조

GPT의 introSort를 원본 harness02에 연결했습니다. 일곱 입력을 통과했고 최대 1,051,860회로 한도 1,143,017회 안에 들었습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
