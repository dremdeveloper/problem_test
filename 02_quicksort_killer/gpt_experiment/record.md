# 실험 기록 — 퀵 정렬 비교 횟수

## 요구
제시된 median-of-three + Lomuto 구현에서 1..20000 순열, 비교 ≥100,000,000.

## 풀이 및 제한
미정 값을 gas로 두고 비교할 때 순위를 확정한다. 비교 후 고정된 순열로 원래 정렬을 재실행하여 100,030,000회와 정렬 정확성을 확인했다. libc qsort 결과는 환경 종속적이다.

## 실측
### results.txt
```text
COMPILE: 0
adaptive comparisons 100030000
fixed permutation comparisons 100030000, sorted OK
library qsort adversarial comparisons 267233 (implementation-dependent)
wall=0.69 sec peak_RSS=768 KiB

PASS execution
```

## 판정
통과
