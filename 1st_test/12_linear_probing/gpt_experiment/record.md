# 실험 기록 — 선형 탐사 평균

## 요구
약 10만 버킷 α=.5,.7,.9,.95, .5/.7에서 오차 ≤.05; 체이닝 비교.

## 풀이 및 제한
균등한 초기 해시 위치 가정에서 성공 탐사는 (1+1/(1-α))/2. 선형 탐사에서 삽입 시 탐사 횟수와 이후 해당 키 성공 탐사 횟수가 같다(삭제 없음). 체이닝은 새 항목을 뒤에 삽입하는 경우의 비교수 집계. 단일 시드 실험이며 GitHub 프롬프트의 20회 평균을 재현한 것은 아님.

## 실측
### results.txt
```text
COMPILE: 0
0.50 linear 1.498950 formula 1.500000 chaining 1.248175 error 0.001050
0.70 linear 2.153167 formula 2.166667 chaining 1.347404 error 0.013500
0.90 linear 5.433435 formula 5.500000 chaining 1.448901 error 0.066565
0.95 linear 9.798962 formula 10.500000 chaining 1.474990 error 0.701038
wall=0.03 sec peak_RSS=1280 KiB

PASS execution
```

## 판정
통과 (문서 조건)
