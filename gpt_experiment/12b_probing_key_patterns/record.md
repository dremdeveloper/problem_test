# 실험 기록 — 키 분포에 따른 선형 탐사

## 요구
m=100000,100003, 무작위/연속/100의 배수, 적재율 .9; 성공·실패 탐사 12개.

## 풀이 및 제한
연속 키는 충돌 없으나 긴 연속 점유 구간 때문에 실패가 매우 비쌈. gcd(100,100000)=100이면 1000개의 90칸 군집, 성공 45.5, 실패 41.95. gcd(100,100003)=1이면 성공 1; 점유 구간 길이 L들의 Σ L(L+1)/2를 m으로 나누고 1을 더해 균등 시작 버킷 실패 평균을 정확히 계산. 실제 없는 32비트 키 표본 평균 대신 균등 버킷 평균을 썼다.

## 실측
### results.txt
```text
100000 random successful 5.4188 unsuccessful exact bucket mean 44.82617
100000 consecutive successful 1.0 unsuccessful exact bucket mean 40501.45
100000 multiple100 successful 45.5 unsuccessful exact bucket mean 41.95
100003 random successful 5.458456478744917 unsuccessful exact bucket mean 47.08547743567693
100003 consecutive successful 1.0 unsuccessful exact bucket mean 40502.03499895003
100003 multiple100 successful 1.0 unsuccessful exact bucket mean 27.54923352299431
wall=2.55 sec peak_RSS=113804 KiB

PASS execution
```

## 판정
부분 통과 (사전 예측 일부, 실패탐사 균등 버킷 계산)
