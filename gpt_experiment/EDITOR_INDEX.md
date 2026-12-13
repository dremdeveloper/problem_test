# 편집자용 Claude/GPT 비교 안내

> GPT 실험 당시의 검토 자료입니다. 기존 의견과 대조해 채택한 내용은 [문제별 최종 판단](../COMPARISON.md), 실제 조건은 [통합 원고](../appendix_final.md)에 있습니다.

기준 저장소: `dremdeveloper/problem_test`, 기준 커밋 `8beb9f6c412bf8d2aae726bf9674d6faf59c11fe`.

기존 문제 폴더의 AI 실험 및 최종 원고는 그대로 유지하고 GPT 실험은 각 문제의 `gpt_experiment/`에 둔다. Claude의 독립 반복 실험과 GPT의 단일 세션 검증은 직접 성공률 비교를 하면 안 된다. GPT 결과는 21개 폴더 전체에 대해 풀이, 검증 기록, 수정 제안을 포함하지만 독립 모델 반복 호출은 아직 없다. 원문에 정답이 포함되어 있었으므로 블라인드 평가가 아니다. GPT의 실측과 Claude의 실측은 환경도 다를 수 있다.

| 확인할 내용 | 기존 저장소 | GPT 추가 디렉터리 |
|---|---|---|
| 전체 문제 판정 | `criteria_and_verdicts.md` | `gpt_experiment/criteria_and_verdicts.md` (v1), `gpt_experiment/REVISION_REPORT.md` (v2) |
| 문제별 원문 | `<문제>/problem.md` | `<문제>/gpt_experiment/problem.md`, `problem_v2.md` |
| 응답 | `<문제>/ai_experiment/answers/` | `<문제>/gpt_experiment/ai_experiment/answers/run01.md` |
| 검증 코드 | `<문제>/check/`, `solution/` | `<문제>/gpt_experiment/check/`, `solution/` |
| 수정 근거 | `changes_for_editor.md` | `gpt_experiment/REVISION_REPORT.md` |
| 독립 반복 실험 | 기존 저장된 응답 | `gpt_experiment/run_experiments.py` (미실행; 수집 전용, 별도 채점 필요) |

## 출판 결정 전에 확인할 핵심

1. 02·11·12번: 기존 최종본의 대체/확장 문제(02b·11b·12b)를 유지한다. 11b는 본문 가지치기 규칙을 명시해야 호출 수를 객관적으로 채점할 수 있다.
2. 15번: CPU 환경에 의존하는 가속률을 합격 조건으로 삼지 말고, 해 개수 및 방문 상태 수를 검증하며 시간은 측정 결과로 기록한다.
3. 16번: 경로가 유효하다는 것과 최단임을 별개로 확인한다. 거리 레이블을 사용한다.
4. 17번: 최소 편집, 양방향 복원, 해시 충돌, 입력 줄 길이와 메모리 정의를 함께 검사한다.
5. 14번: 거리 히스토그램 및 독립 전이 검증을 추가하고, 이를 통과하기 전에는 검증 완료로 표기하지 않는다.

## 독립 호출 및 채점 상태

원래 프롬프트 21종 × 10회 = 210회, 개정 프롬프트도 동일하게 실행하면 추가 210회. 서로 다른 문제 버전의 결과를 하나의 성공률로 섞지 않는다. 실행기 기본 동작은 dry-run이며 `--execute`를 명시하면 유료 API 호출을 한다. 반환 텍스트와 메타데이터만 저장하며 자동 실행이나 자동 채점을 하지 않는다. 컴파일, 제한된 샌드박스 실행, 문제별 채점 및 원고 수정은 추가 작업이다. 10회 실행한 프로그램 테스트 또는 10개 시드는 독립 모델 응답 10회와 다르다.

## v3 추가 실험 (후속)

이 단계의 자료는 [검증 보고서](VALIDATION_REPORT_V3.md)와 [GPT 편집 권고](FINAL_PROBLEM_RECOMMENDATIONS.md)에 있습니다. 21개 폴더 각각 10개 검증 그룹, 총 210/210 통과. 동일 세션 검증이지 독립 AI 답변 성공률은 아니다. `verify_v3.py`로 재현 가능하며 `verification_v3.log`는 실제 실행 기록이다. v1·v2의 실패와 수정 이력은 그대로 남겼다.
