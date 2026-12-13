# 실험 기록 — 힙 비교

## 요구
무작위/오름차순 N=100만, 삽입/상향식 비교 횟수.

## 풀이 및 제한
무작위 순열에서 삽입 키가 조상으로 여러 단계 올라갈 확률은 작아 평균 이동 횟수는 상수 규모. 오름차순은 삽입마다 깊이만큼 이동. 상향식 비교 상한은 각 노드 높이의 두 배를 합산하면 2N 미만.

## 실측
### results.txt
```text
COMPILE: 0
random insert 2281575 2.281575
random build 1881314 1.881314
ascending insert 17951445 17.951445
ascending build 1999974 1.999974
wall=0.17 sec peak_RSS=8320 KiB

PASS execution
```

## 판정
통과
