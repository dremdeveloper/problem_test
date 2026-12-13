# 실험 기록 — 해시 충돌

## 요구
FNV-1a 소문자 길이 ≤100, 서로 다른 문자열 32,768개, 생성 1초 이내. 31 해시 시드 방어도 확인.

## 풀이 및 제한
각 단계의 현재 해시에서 6글자 충돌 쌍을 찾고, 15개 단계의 두 선택을 조합한다. 충돌한 상태에서 같은 다음 블록을 적용하면 상태가 같다. 31 해시는 같은 길이일 때 초깃값의 기여가 seed×31^length로 같아 시드만 바꾸면 충돌이 유지된다. 해시 실험은 로컬 함수에서만 수행했다.

## 실측
### results.txt
```text
COMPILE: 0
hash31: 32768 distinct blocks, seeds 0 and 987654 verified
FNV-1a: 32768 strings, length 90, attempts 997002, hash 1450718844, elapsed 0.042805 s
wall=0.04 sec peak_RSS=12800 KiB

PASS execution
```

## 판정
통과
