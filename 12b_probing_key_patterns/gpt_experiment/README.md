# GPT 실험 · 선형 탐사와 키 분포

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　같은 적재율에서 키 분포를 바꾸고 실패 탐색의 표본을 명시합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **부분 통과 (사전 예측 일부, 실패탐사 균등 버킷 계산)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 풀이는 모든 시작 칸에 같은 확률을 줬습니다. V2는 삽입된 키를 제외한 32비트 키 수로 가중했습니다. 연속 키와 m=100,000에서 두 값은 40,501.45와 약 40,501.60입니다.

## 원본 기준과 대조

100의 배수에서 성공 탐색 평균은 m=100,000일 때 45.50, m=100,003일 때 1.00으로 일치했습니다. 기존의 실패 탐색 100만 표본과 이론 평균은 같은 수치가 될 필요가 없습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
