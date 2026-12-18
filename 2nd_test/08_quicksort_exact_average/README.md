# 문제 08 퀵 정렬 비교 횟수의 정확한 공식 (09장)

**유지, 활동 추가**　식을 받으면 끝나던 문제에, 키가 모두 다르다는 가정을 깨는 예측 실험을 더했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/08_quicksort_exact_average/README.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10, 예측 10번 모두 맞음(2.72, 2.7로 적은 답 포함). 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/ans08.txt | N = 1~8의 평균. 한 줄에 `N 분자/분모`(2차에서 새로 만듦) |

```sh
diff my08.txt check/ans08.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/average.c | 전수 평균, 점화식, 닫힌식 대조와 N = 100만 측정, 이진 탐색 트리의 평균 깊이 |
| solution/duplicates.c | 값의 종류를 줄였을 때의 비교 횟수 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

값의 종류를 100가지까지 줄이면 본문 코드의 재귀가 1만 단계까지 깊어지고 오래 걸립니다. 원고에는 1,000가지까지만 넣었습니다.
