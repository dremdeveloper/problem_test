# 문제 04 회의실 배정 기준의 반례 찾기 (15장)

**유지, 정답 보강**　빠져 있던 몸풀기의 답과 무작위로는 반례가 거의 안 나온다는 수치를 정답에 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/04_meeting_min_overlap/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/check04.c | 회의 목록이 반례인지 판정합니다. `--closed`를 주면 끝과 시작이 같아도 겹친다고 봅니다. |
| check/example_11.txt | 정답의 회의 11개 반례 |
| check/example_9_count_once.txt | 처음 한 번만 세는 규칙의 회의 9개 반례 |
| check/greedy_rules.h | check04가 쓰는 계산 코드 |

```sh
gcc -O2 check/check04.c -o check04
./check04 my_meetings.txt
./check04 --closed my_meetings.txt
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/search.py | 본문 규칙 그대로의 계산, 몸풀기 확인, 무작위 배치 시험 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

회의 10개 이하에는 반례가 없다는 사실은 1차의 전수 조사(5억 7,600만 가지)를 근거로 하며 2차에서 다시 돌리지는 않았습니다.
