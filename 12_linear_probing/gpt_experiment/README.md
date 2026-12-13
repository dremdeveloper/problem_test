# GPT 실험 · 선형 탐사 평균식

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

> 이전 안의 실험 기록입니다. [최종 12번](../../12b_probing_key_patterns/)과 구분해 읽어 주세요.

**최종 의견**　무작위 키 식은 12b의 기준선으로 쓰고 한 번의 오차로 판정하지 않습니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과 (문서 조건)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 결과는 한 시드의 값입니다. V3에서 적재율 0.7, 시드 1의 값은 2.232465로 이론값 2.166667과 0.065798 차이가 났습니다.

## 검증 범위

GPT의 10개 시드와 기존의 20회 평균은 서로 다른 실험입니다. 한 시드의 오차가 0.05를 넘은 사실을 기존 평균 기준의 실패로 해석할 수 없습니다.

[코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
