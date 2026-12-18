# 프로젝트 13 8-퍼즐의 모든 배치 탐색하기 (10장, 13장)

**유지, 활동 추가**　방문한 배치 수만으로는 잡을 수 없는 실수를 하나 넣어, 무엇을 대조해야 하는지 직접 보게 했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/13_8puzzle_all_states/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans13.txt | 거리마다 배치 수. 한 줄에 `거리 개수` |

```sh
./my_program > my13.txt
diff my13.txt check/ans13.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/puzzle.c | 거리표 출력, `--info`로 메모리와 검사 결과. -DWRAP은 행 경계를 넘는 오류 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

15-퍼즐 확장은 정답과 확인 도구가 없는 자유 과제입니다.
