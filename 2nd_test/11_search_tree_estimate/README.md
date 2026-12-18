# 문제 11 끝까지 돌리기 전에 탐색 크기 재기 (12장, 14장)

**유지, 정답 보강**　물음에만 있고 답이 없던 가지치기 위치의 효과를 넣고, 추정 실험을 두 번째 난수로 다시 해 흔들리는 폭을 보여 줍니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/11b_search_tree_estimate/README.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10, 예측 기댓값은 10번 모두 맞음. (다)는 9번 맞고 run08 1번이 "9번 그대로"라고 틀림. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans11.txt | 'N 목푯값 호출수 해의수' 10줄 |
| check/in11.txt | 'N 목푯값' 10줄 |

```sh
./my_program < check/in11.txt > my11.txt
diff my11.txt check/ans11.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/subset.c | 정확한 계산, 끝까지 돌리기(`--run`), 추정(`--est`), 첫 선택 비율(`--first`), 가지치기 이동(`--move`), N-Queen 추정(`--queen`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

1차에서는 이 문제를 AI에게 묻지 않았습니다. 2차 독립 실험에서 열 번 물었더니 열 번 모두 확인 도구를 통과했고, 예측은 한 번만 (다)의 수치를 틀렸습니다.
