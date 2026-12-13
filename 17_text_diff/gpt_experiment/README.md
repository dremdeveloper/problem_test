# GPT 실험 · 텍스트 비교기

[문제별 최종 판단](../record.md) · [현재 문제](../problem.md) · [기존 Claude 실험](../ai_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　두 파일이 복원되고 공통 줄 수가 최장 공통 부분 수열의 길이와 같은지 확인합니다.

## 실험 순서

1. [당시 조건 요약](problem.md)과 [답안](ai_experiment/answers/run01.md)으로 얻은 [당시 판정](record.md)은 **부분 통과 (C++ 및 제한된 대형 입력)**입니다. [실행 출력](check/results.txt)은 이때의 기록입니다.
2. [개정 제안](problem_v2.md)과 [검토 결과](ai_experiment/summary_v2.md)를 구분해 읽으세요. [개정 실행 로그](check/revision_results.txt)
3. [V3 검사 10개](ai_experiment/validation_v3/summary.md)는 한 세션에서 만든 프로그램을 시험한 결과입니다. 독립적인 GPT 답변 10회에 대한 채점표로 해석할 수 없습니다.

GPT 최초 C++ 실험은 가운데 2,000줄을 교체한 다른 자료였습니다. 개정 C 코드는 줄당 최대 255바이트로 제한하고 충돌·빈 파일·중복 줄 등을 검사했습니다.

## 원본 기준과 대조

GPT 개정 C 코드에 원본 생성기의 1만 줄과 10만 줄 시험을 적용해 check17을 모두 통과했습니다. 큰 시험은 공통 99,324줄, 삭제 676줄, 추가 661줄입니다. 10만 줄 시험에서 비교기만 측정한 최대 상주 메모리는 54,636 KiB로 100MB 이내였습니다.

[추가 대조 로그](check/cross_check.log) · [코드](solution/) · [검사 자료](check/) · [공통 재현 방법](../../gpt_experiment/)
