# 실험 기록 — 2×2 큐브

## 요구
HTM·QTM, 상태 3674160, 방문과 거리 ≤4MB(큐 제외).

## 풀이 및 제한
DBL 조각 고정, 7! 순열과 3^6 방향 좌표를 별도 rank. U/R/F 회전 테이블을 만들고 4회 복원 검사. 1바이트 거리 3674160, BFS 큐 별도. HTM 최대11 2644개, QTM 최대14 276개.

## 실측
### results.txt
```text
COMPILE: 0
HTM states 3674160 max 11 farthest 2644 distance bytes 3674160 queue bytes 14696640
0 1
1 9
2 54
3 321
4 1847
5 9992
6 50136
7 227536
8 870072
9 1887748
10 623800
11 2644
QTM states 3674160 max 14 farthest 276 distance bytes 3674160 queue bytes 14696640
0 1
1 6
2 27
3 120
4 534
5 2256
6 8969
7 33058
8 114149
9 360508
10 930588
11 1350852
12 782536
13 90280
14 276
wall=0.62 sec peak_RSS=18560 KiB

PASS execution
```

## 판정
통과
