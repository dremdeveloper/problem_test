# 실험 기록 — 100만 교차로

## 요구
인접 리스트, 배열/최소 힙 Dijkstra, 경로 출력.

## 풀이 및 제한
무방향 격자에 1..100 가중치. 배열 탐색 O(V²), 힙 중복 push 및 stale skip O((V+E)log V). 배열은 2초 cap; 10만·100만에서 중단. 경로의 인접 간선과 총 비용 검증. 원래 GitHub는 C 직접 구현 최소힙 요구: 이번 C++ priority_queue 실험은 알고리즘 조건만 검증.

## 실측
### results.txt
```text
COMPILE: 0
10000 array 4667 0.111238 heap 4667 0.00171928 path 207
100000 array timeout 2.00183 heap 15710 0.0251091 path 709
1000000 array timeout 2.01179 heap 46679 0.264991 path 2085
wall=4.65 sec peak_RSS=84848 KiB

PASS execution
```

## 판정
부분 통과 (C++/표준 힙, 배열 timeout)
