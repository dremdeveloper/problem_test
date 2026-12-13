# 실험 기록 — 탐색 트리 호출수 예측

## 요구
주어진 N=8..14 호출·시간으로 N=17을 실행 전에 예측.

## 풀이 및 제한
14→15,15→16,16→17의 증가율을 6.2,6.6,7.0으로 사전 설정한 단순 외삽. 이후 동일 탐색 트리를 방문하는 bitmask로 실제 호출 수 계측. 시간은 주어진 책의 for-loop 환경 추정치이고 bitmask CPU 실측과 직접 비교할 수 없다.

## 실측
### results.txt
```text
COMPILE: 0
prediction calls 7836583921 time 387.27 sec (book-loop calibration only)
14 calls 27358553 solutions 365596 bitmask cpu 0.154
15 calls 171129072 solutions 2279184 bitmask cpu 0.954
16 calls 1141190303 solutions 14772512 bitmask cpu 6.434
17 calls 8017021932 solutions 95815104 bitmask cpu 43.333
wall=53.04 sec peak_RSS=512 KiB

PASS execution
```

## 판정
부분 통과 (호출수 검증, 원본 for-loop 시간 미실측)
