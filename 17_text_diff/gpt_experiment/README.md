# GPT 실험 · 텍스트 비교기

[문제별 최종 판단](../record.md) · [기존 Claude 실험](../claude_experiment/summary.md) · [전체 판단표](../../COMPARISON.md)

**최종 의견**　두 파일이 복원되고 공통 줄 수가 최장 공통 부분 수열의 길이와 같은지 확인합니다.

[GPT 통합 결과](summary.md) · [채택한 문제와 정답](../problem.md)

## 실험 자료

[첫 답안](answers/run01.md) · [당시 기록](record.md) · [첫 실행](check/results.txt) · [개정 실행](check/revision_results.txt) · [원본 대조](check/cross_check.log) · [검사 10개](validation_v3/index.md)

[당시 질문](prompt.md) · [수정 제안](prompt_patch.md) · [채점 자료](grade/) · [풀이 코드](solution/) · [검사 자료](check/)

GPT 개정 C 코드에 원본 생성기의 1만 줄과 10만 줄 시험을 적용해 check17을 모두 통과했습니다. 큰 시험은 공통 99,324줄, 삭제 676줄, 추가 661줄입니다. 10만 줄 시험에서 비교기만 측정한 최대 상주 메모리는 54,636 KiB로 100MB 이내였습니다.

[공통 재현 방법](../../gpt_experiment/) · [통합 전 문제와 요약 이력](https://github.com/dremdeveloper/problem_test/tree/7381b43a627754a77676ad937dceeed4eb8a6f34/17_text_diff/gpt_experiment)
