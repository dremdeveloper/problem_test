# 문제 10 가장 키가 큰 AVL 트리 (07장)

판단: 유지하되 높이 정의를 보충했습니다. 07장 getHeight( )는 노드 하나짜리 트리를 0으로 돌려주므로, 문제에서 노드 하나를 높이 1로 센다는 점과 1을 더해 비교하라는 문장을 넣었습니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/check10.c | 확인 도구. 삽입 순서 파일을 07장 AVL 삽입에 그대로 넣어 회전이 없고 높이와 노드 수가 맞는지 판정합니다. |
| check/avl_book.h | 07장 AVL 코드(회전 횟수를 세는 줄만 추가) |
| check/sample_level.txt | 정답 예(레벨 순서) |
| check/sample_ascending.txt | 틀린 예(오름차순) |
| solution/tallest_avl.c | 최소 노드 수와 피보나치 수를 비교하고, 레벨 순서로 넣어 h = 1~10에서 회전이 없는지 확인합니다. |

## 실행

```sh
make
bin/10_check10 10_tallest_avl/check/sample_level.txt        # 통과
bin/10_check10 10_tallest_avl/check/sample_ascending.txt    # 실패
bin/10_tallest_avl
```

## 확인한 값

- 최소 노드 수 1, 2, 4, 7, 12, 20, 33, 54, 88, 143(h = 1~10) = F(h + 2) - 1
- 노드 20개, 높이 6: 13 8 18 5 11 16 20 3 7 10 12 15 17 19 2 4 6 9 14 1
- 레벨 순서로 넣으면 높이 10, 노드 143개까지 회전이 한 번도 없습니다.
