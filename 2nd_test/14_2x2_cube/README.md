# 프로젝트 14 2 × 2 큐브의 최장 거리 구하기 (10장, 13장)

**유지, 설명 보강**　왜 세 면만 돌리면 되는지 설명하고, 어떤 오류가 어떤 검증에 걸리는지 표로 정리했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/14_2x2_cube/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans14_htm.txt | 180도 돌리기도 한 번으로 셀 때의 거리표 |
| check/ans14_qtm.txt | 90도 돌리기만 한 번으로 셀 때의 거리표 |

```sh
./my_program htm > h.txt && diff h.txt check/ans14_htm.txt && echo 통과
./my_program qtm > q.txt && diff q.txt check/ans14_qtm.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/cube.c | 두 거리표(`htm`, `qtm`), 네 가지 검사(`--check`), 틀린 회전 정의 일곱 가지(`--mutants`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

3 × 3 큐브 조사는 참고 자료를 읽는 활동이며 정답 확인이 없습니다.
