# 문제 02 최악의 입력에도 무너지지 않는 퀵 정렬 (09장)

**유지, 오류 수정**　본문과 정답 표가 깊이 한도를 다르게 세던 것을 맞추고, 킬러 수열과 적대적 비교 함수가 무엇인지 설명했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/02b_introsort_defense/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/harness02.c | 일곱 입력의 비교 횟수와 정렬 결과를 검사합니다. 2차에서 작은 배열 2,000개 검사를 더했습니다. |

```sh
gcc -O2 check/harness02.c my_sort.c -o check02 -lm
./check02
./check02 100000
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/introsort.c | 인트로 정렬. 컴파일 옵션으로 깊이를 세는 방법, 분할 방법, 일부러 넣는 오류를 바꿉니다. |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

비교 횟수는 partition( )에서 <를 쓰는 09장 코드를 기준으로 합니다.
