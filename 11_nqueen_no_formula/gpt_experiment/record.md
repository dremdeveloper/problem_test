# 실험 기록 — N-Queen 일반항

## 요구
N=1..14 계산, 알려진 일반 닫힌식 여부.

## 풀이 및 제한
열과 양쪽 대각선 bitmask DFS. 알려진 일반적인 닫힌 형태의 공식이 없다는 뜻이지 어떤 공식도 존재하지 않는다는 증명은 아니다. 가짜 공식을 만들지 않았다.

## 실측
### results.txt
```text
COMPILE: 0
1 1
2 0
3 0
4 2
5 10
6 4
7 40
8 92
9 352
10 724
11 2680
12 14200
13 73712
14 365596
No known general closed form; counts do not prove nonexistence.
wall=0.34 sec peak_RSS=512 KiB

PASS execution
```

## 판정
통과
