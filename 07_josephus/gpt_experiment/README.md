# GPT 실험 · 요세푸스 생존자

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　작은 원의 제거 순서와 64비트 대형 입력을 함께 확인합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **통과**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요.
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT는 한 바퀴에 여러 사람을 제외하고 원래 번호로 복원했습니다. V3는 K=1~10에서 점화식과 직접 제거를 대조했습니다.

## 원본 기준과 대조

GPT 내부의 0부터 세는 답을 1부터 세는 번호로 바꿔 ans07.txt 605행과 맞췄습니다. N=10¹⁸, K=3은 774,011,304,974,515,843번입니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
