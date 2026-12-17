# 문제 06 스택으로 정렬할 수 있는 순열 (05장)

**유지, 활동 추가**　AI에게 증명을 맡기기 전에 틀린 증명으로 검토자를 먼저 시험하는 활동을 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/06_stack_sortable/README.md)

AI 활용 방식: 검토형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans06.txt | N = 1~8과 15의 개수. 한 줄에 `N 개수`(2차에서 새로 만듦) |
| check/ans06_k.txt | 칸 수 K별 개수. 한 줄에 `N K=1 K=2 …`(2차에서 새로 만듦) |

```sh
diff my06.txt check/ans06.txt && echo 통과      # N 개수
diff my06_k.txt check/ans06_k.txt && echo 통과  # N K별 개수
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/false_proof.py | 이웃한 세 수만 보는 틀린 주장의 반례를 셉니다. |
| solution/stack.py | 실제 정렬, 세 수의 모양, 점화식, 경로 세기를 서로 대조합니다. |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

틀린 주장을 여러 AI에게 실제로 물어보는 실험은 하지 않았습니다. AI가 반례를 바로 찾더라도 활동은 성립합니다.
