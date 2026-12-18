# 문제 10 가장 키가 큰 AVL 트리 (07장)

**유지, 도구 수정, 활동 추가**　잘못된 키도 통과시키던 확인 도구를 고치고, 회전 없는 삽입 순서를 세는 확장을 더했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/10_tallest_avl/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/avl_book.h | 07장 AVL 코드(회전 횟수를 세는 줄만 더함) |
| check/check10.c | 삽입 순서 검사기. 2차에서 키의 범위와 매 단계의 순서, 높이, 균형 검사를 더했습니다. |

```sh
gcc -O2 check/check10.c -o check10
./check10 my_order.txt
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/count_by_insert.c | 같은 수를 07장 코드에 실제로 넣어 센 독립 대조(노드 12개까지) |
| solution/count_orders.c | 회전 없는 삽입 순서의 수(부분집합 동적 계획법) |
| solution/tallest.py | 레벨 순서와 전위 순서를 만들고 매 단계를 검사합니다. |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

확장까지 하면 AI 활용 필요성은 "상"에 해당합니다. 확장은 선택 과제이므로 기준 1은 "중"으로 두었습니다.
