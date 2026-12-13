# GPT 실험 · 해시 충돌

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　문자열 파일을 독립 검사기로 채점하고 생성 시간은 따로 기록합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 풀이는 길이 90인 32,768개의 해시 일치를 내부에서 확인했습니다. V3는 짧은 문자열에서 해시 계산과 초기값만 점검했습니다.

## 원본 기준과 대조

최초 코드를 다시 실행해 내부 검사 결과를 재현했습니다. 코드가 문자열 전체를 출력하지 않아 GPT 산출물을 check01로 독립 판정한 기록은 없습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
