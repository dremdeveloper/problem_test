# 문제 05 스트레스 테스트 공장 만들기 (07장, 09장, 14장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/05_stress_test_factory/record.md) · [수정 기록](../gpt_experiment/05_stress_test_factory/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/05_stress_test_factory/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.1 문제 05입니다.

원고 초안은 '07장의 이진 탐색 트리 검사 함수, 09장의 이진 탐색, 14장의 0/1 배낭 문제'를 검증하라고 했지만 세 가지 모두 본문에 없습니다. 최종 원고는 본문에 실제로 있는 09장 실전 문제 01(회의 일정 겹침 확인)과 14장 실전 문제 01(동전 개수 최소화)을 쓰고, 이진 탐색 트리는 07장에서 배운 성질을 검사하는 함수를 독자가 직접 짜도록 했습니다.

## 확인 도구(check/)

| 파일 | 하는 일 |
| :---- | :---- |
| tree_iface.h | 독자의 생성기가 지킬 약속. `typedef struct TNode { struct TNode *left, *right; } TNode;`와 `TNode *random_tree(int n);` |
| harness05.c | 노드 3개(모양 5가지)를 10만 번, 4개(14가지)를 14만 번, 5개(42가지)를 42만 번 만들어 모양별 빈도를 세고 카이제곱 값으로 판정합니다. 기준은 자유도 4, 13, 41의 99% 값인 13.28, 27.69, 64.95입니다. 트리마다 노드 수가 정확히 n개인지도 봅니다. |

```
gcc -O2 check/harness05.c my_tree.c -o check05 && ./check05
```

생성기가 노드에 키 같은 다른 값을 붙이고 싶다면 TNode를 구조체의 첫 멤버로 두면 됩니다(solution/insert_tree_ref.c 참고).
## 풀이와 실험(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| uniform_tree_ref.c | 카탈란 수로 왼쪽 서브트리 크기를 고르는 생성기 | harness05 통과(카이제곱 노드 4개 13.5, 5개 35.7 안팎) |
| insert_tree_ref.c | 무작위 순서 삽입 생성기(떨어져야 정상) | harness05 실패 |
| shape_frequency.c | 노드 3, 4개의 모양별 빈도 비교 | 삽입: 균형 모양 0.3315, 나머지 0.166 안팎. 카탈란: 0.1993~0.2004 |
| factory.c, random_tree.h | 공장 본체. 세 함수마다 올바른 함수와 틀린 함수를 넣어 반례를 찾고 줄임 | 틀린 이진 탐색 트리 검사: 4번째 입력에서 노드 3개 반례. 정렬하지 않은 겹침 확인: 원소 26개를 6개로. 그리디 동전: [21, 8, 7]. 줄이기 비교: 델타 디버깅 56번, 하나씩 빼기 1,997번 |
