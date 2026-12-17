# 실험 기록 — 인트로 정렬

## 요구
cmp만 사용하여 일곱 입력에서 비교 ≤4Nlog₂N 및 정렬 성공.

## 풀이 및 제한
깊이 한도 2⌊log₂N⌋, 세 값 중앙값 및 3-way 분할, 한도 소진 시 힙 정렬. 작은 쪽 먼저 재귀해 스택 깊이 제한. 적대 비교자의 일곱 번째 테스트 포함.

## 실측
### results.txt
```text
COMPILE: 0
case 1 calls 330254 sorted 1 limit 1
case 2 calls 951162 sorted 1 limit 1
case 3 calls 876610 sorted 1 limit 1
case 4 calls 20003 sorted 1 limit 1
case 5 calls 736367 sorted 1 limit 1
case 6 calls 794176 sorted 1 limit 1
case 7 calls 1051860 sorted 1 limit 1
wall=0.03 sec peak_RSS=768 KiB

PASS execution
```

## 판정
통과
