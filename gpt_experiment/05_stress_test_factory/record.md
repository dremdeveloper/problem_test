# 실험 기록 — 스트레스 테스트 공장

## 요구
동일 노드 수 모든 이진 트리 모양 균등, 배열/트리 반례 축소. BST·이진 탐색·0/1 배낭 검증.

## 풀이 및 제한
카탈란 수 가중치 C(k)C(n-1-k)로 왼쪽 크기를 뽑고 양쪽 재귀. C 구현은 rejection sampling으로 모듈로 편향을 줄이고 N≤30 범위. 배열은 델타 디버깅, 트리는 서브트리 삭제 또는 자식 승격. Python 오라클로 세 알고리즘 10000회씩 대조.

## 실측
### c_results.txt
```text
shapes 3: 10036 10049 10042 9835 10038
shapes 4: 3432 3659 3596 3595 3671 3566 3568 3519 3517 3555 3630 3541 3589 3562
tree minimized nodes 3
array minimized [42]
```

### results.txt
```text
shape 3 5 [9946, 9952, 9995, 10052, 10055]
shape 4 14 [3484, 3512, 3537, 3542, 3547, 3549, 3554, 3562, 3578, 3596, 3602, 3641, 3645, 3651]
10000 cross-checks each OK
shrunk counterexample [(4, 4)]
tree shrunk (10, (5, None, (12, None, None)), None)
PASS execution
```

## 판정
통과 (C와 Python 분리)
