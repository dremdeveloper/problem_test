# 문제 10 가장 키가 큰 AVL 트리 (07장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/10_tallest_avl/record.md) · [수정 기록](../gpt_experiment/10_tallest_avl/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/10_tallest_avl/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.2 문제 10입니다.

07장 코드의 getHeight( )는 빈 트리를 −1, 노드 하나짜리 트리를 0으로 돌려줍니다. 문제는 노드 하나짜리 트리의 높이를 1로 보므로, 확인 도구는 07장 높이에 1을 더해 판정합니다.

## 확인 도구(check/)

| 파일 | 하는 일 |
| :---- | :---- |
| avl_book.h | 07장 avl_tree.c를 그대로 옮기고 회전 횟수를 세는 줄만 더한 파일 |
| check10.c | 삽입 순서 파일을 07장 삽입 함수에 그대로 넣으며 삽입마다 회전 횟수와 높이를 출력합니다. 노드 20개, 높이 6, 회전 0번이면 통과입니다. |

```
gcc -O2 check/check10.c -o check10
./check10 my_order.txt      # 키를 공백이나 줄바꿈으로 구분해 순서대로
```

## 풀이(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| tallest_avl.c | 최소 노드 수, 최소 노드 AVL 트리를 레벨 순서로 넣어 높이 10까지 확인, 그럴듯하지만 틀린 순서 시험 | 1, 2, 4, 7, 12, 20, 33, 54, 88, 143 = F(h + 2) − 1. 높이 10, 노드 143개까지 회전 0번. 전위 순서는 3번째 삽입에서 첫 회전, 모두 18번, 높이 5. 오름차순은 15번 |
| answer_order.txt | 정답 순서 하나: 13 8 18 5 11 16 20 3 7 10 12 15 17 19 2 4 6 9 14 1 | check10 통과 |
