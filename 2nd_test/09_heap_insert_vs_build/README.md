# 문제 09 힙은 하나씩 넣어도 빠를까? (08장)

**유지, 활동 추가**　그럴듯하지만 틀린 설명("절반씩 줄어드니 평균 1단계")을 측정으로 가려내는 활동을 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/09_heap_insert_vs_build/README.md)

AI 활용 방식: 예측형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　예측 10번 모두 1%포인트 안에서 맞음. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

이 문제는 정답 파일을 따로 두지 않습니다. 측정값이 난수에 따라 달라지므로 정답 확인의 표와 비교합니다.

```sh
정답 파일이 따로 없습니다. 정답 확인의 표와 비교하세요.
gcc -O2 solution/heap.c -o heap && ./heap
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/heap.c | 두 방법의 비교 횟수, 힙 성질과 원소 보존 검사, 상한 확인 |
| solution/levels.c | 새 원소가 올라간 단계 수의 분포 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

값은 난수에 따라 소수 셋째 자리에서 달라집니다. 채점은 표와 0.05 이내인지로 보면 됩니다.
