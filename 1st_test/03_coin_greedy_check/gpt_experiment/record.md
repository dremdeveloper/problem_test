# 실험 기록 — 동전 그리디

## 요구
최대 50종, 단위 ≤10^9, 최소 반례를 1초 이내 찾기.

## 풀이 및 제한
Pearson 후보: 내림차순 c에서 c[i-1]-1의 그리디 표현 g를 구하고 j≥i에 대해 g[j]를 1 증가, 뒤는 0. 후보의 그리디 개수가 표현 개수보다 크면 반례. O(n³). 작은 체계 9401개 DP 대조. 7,5,1의 최소 반례는 11이 아닌 10.

## 실측
### c_results.txt
```text
large 1000000006 time 0.00000100
```

### results.txt
```text
warmup 10
large 1000000006 seconds 0.0002130430000022443
cross-check systems 9401
wall=2.11 sec peak_RSS=95512 KiB

PASS execution
```

## 판정
통과
