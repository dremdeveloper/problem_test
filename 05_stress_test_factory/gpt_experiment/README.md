# GPT 실험 · 스트레스 테스트 공장

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　본문의 세 함수를 유지하고 트리 생성과 반례 축소를 따로 채점합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과 (C와 Python 분리)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 실험은 초안의 이진 탐색과 0/1 배낭을 포함했습니다. V3는 트리 표본과 배열·트리의 단일 축소 가능성을 확인했습니다.

## 원본 기준과 대조

노드 표현을 TNode로 변환해 원본 harness05에 연결했습니다. 노드 3·4·5개의 카이제곱 값은 1.2, 7.2, 33.8이었습니다. 이 검사는 회의와 동전 함수의 정확성을 보장하지 않습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
