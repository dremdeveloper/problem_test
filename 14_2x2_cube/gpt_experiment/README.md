# GPT 실험 · 2×2 큐브

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　두 회전 규칙의 전체 거리표와 한 번의 회전이 올바른지 함께 확인합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 풀이도 3,674,160개 상태를 얻었습니다. V3는 별도 3차원 스티커 모델로 10개 시드에서 각각 1,000번 회전해 조각의 위치와 방향을 대조했습니다.

## 원본 기준과 대조

원본 HTM 12행과 QTM 15행이 GPT 코드의 거리표와 모두 일치했습니다. GPT의 거리 배열은 3,674,160바이트이고 별도 큐는 14,696,640바이트입니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
