# 프로젝트 15 N-Queen 속도 경쟁 (12장)

**유지, 오류 수정**　가운데 열 실수로 틀리는 N이 네 개가 아니라 다섯 개임을 바로잡고, 채점 기준인 방문 수 표를 정답에 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/15_nqueen_speed/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10, 예측 10번 모두 맞음. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans15.txt | 'N 해의개수' 18줄 |

```sh
./my_program > my15.txt      # 한 줄에 N 해의개수
diff my15.txt check/ans15.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/queens.c | 기준, 대칭, 스레드의 해와 방문 수, 시간(`--time`), 가운데 열 실수(`--mistake`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

N = 18의 해는 2차에서 다시 돌리지 않았습니다(1차 기록 666,090,624개).
