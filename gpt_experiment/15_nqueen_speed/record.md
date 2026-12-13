# 실험 기록 — N-Queen 속도 경쟁

## 요구
N=17 동일 컴퓨터 기준 10배 이상, N=1..12 대조.

## 풀이 및 제한
첫 행 반사 대칭, 두 행으로 세분화한 OpenMP 동적 스케줄링. 홀수 중앙 열은 가중치 1. 정답은 같지만 실측 5.802배로 10배 조건 실패. 이 환경 CPU quota 4코어이며, 두 N=17 실험이 일부 동시에 실행되어 엄밀한 독립 성능 비교가 아니다.

## 실측
### results.txt
```text
COMPILE: 0
base 95815104 44.159441 sec
parallel 95815104 7.610826 sec speedup 5.802 threads 4
wall=51.83 sec peak_RSS=768 KiB

PASS execution
```

## 판정
실패 (속도 목표 미달)
