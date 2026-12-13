# GPT 실험 기반 문제 개선 v2

> GPT 실험 당시의 검토 자료입니다. 기존 의견과 대조해 채택한 내용은 [문제별 최종 판단](../COMPARISON.md), 실제 조건은 [통합 원고](../appendix_final.md)에 있습니다.

기존 v1 전체와 v2 수정안, 새 검증 코드/로그를 담은 파일 묶음이다.

- `REVISION_REPORT.md`: 21개 전수 검토, 최종 17개 채택 권고, 수정 사유
- `../*/gpt_experiment/problem_v2.md`: 문제별 개정 조건 및 근거
- `../*/gpt_experiment/ai_experiment/prompt_patch.md`: 기존 GitHub 프롬프트에 덧붙일 변경 조건
- `../*/gpt_experiment/ai_experiment/summary_v2.md`: 검증 상태, 독립 호출 미수행 표시
- 04, 11b, 12b, 15, 16, 17의 `check/revision_results.txt`: 새 실제 실행 로그
- `run_experiments.py`: 독립 API 호출 재현용 (미실행)
- 기존 `problem.md`, `record.md`, `solution/`, `ai_experiment/answers/run01.md` 등은 보존

v2의 주요 결론은 11b 가지치기 명세 고정, 12b 실패 탐색 분포 정의, 15 환경 독립적 판정, 16 최단성 증명, 17 메모리/양방향 복원 검증이다. 10개 시드 등의 실제 프로그램 검증은 모델 10회 호출을 대신하지 않는다. 개정안의 모든 새 조건이 이미 실행으로 검증된 것은 아니며, 최종 출판 확정에는 개정 문제의 독립 모델 검증 및 교차 검토가 남아 있다.
