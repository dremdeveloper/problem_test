# 실험 기록 — 텍스트 diff

## 요구
10만 줄, 100MB 이내, 모든 삭제/추가 출력.

## 풀이 및 제한
문자열 동일성 확인 해시 인턴, 공통 접두/접미 제거, Hirschberg 순방향·역방향 행을 사용해 LCS 분할. 결과 재생 검증 및 작은 LCS 1000개 DP 대조. 10만 줄 중 중앙 2000줄 교체 테스트에서 100MB 이하. 임의 길이 줄에 대한 절대 메모리 상한 보장은 없음. C++ 구현이라 C 요구는 미충족.

## 실측
### results.txt
```text
COMPILE: 0
lines 100000,100000 LCS 98000 deleted 2000 added 2000 replay OK
1000 small LCS cross-checks OK
wall=0.05 sec peak_RSS=24500 KiB

PASS execution
```

## 판정
부분 통과 (C++ 및 제한된 대형 입력)
