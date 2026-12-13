# 프로젝트 13 8-퍼즐의 모든 배치 탐색하기 (10장, 13장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/13_8puzzle_all_states/record.md) · [수정 기록](../gpt_experiment/13_8puzzle_all_states/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/13_8puzzle_all_states/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

판단: 유지하되 메모리 조건을 명확히 했습니다. 원래 조건은 대기열을 포함하는지 적혀 있지 않았는데, 대기열을 9!칸 int 배열로 잡으면 그것만 1.4MB라서 조건을 지키지 못합니다. 대기열을 포함한다고 적고 원형 대기열로 지키는 방법을 정답에 넣었습니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/ans13.txt | 거리별 배치 수("거리 배치수") |
| solution/rank_bfs.c | 순열 번호 + 1바이트 배열 너비 우선 탐색. 번호 되돌리기 검증, 홀짝 확인, 대기열 최대 크기 측정 |
| solution/circular_queue_bfs.c | 32,768칸 원형 대기열로 1MB 안에 탐색 |
| solution/string_hash_bfs.c | 문자열 + 해시 테이블 방식의 메모리 측정 |
| solution/puzzle_common.h | 공용 코드 |

## 실행

```sh
make
bin/13_rank_bfs
bin/13_circular_queue_bfs
bin/13_string_hash_bfs
```

## 확인한 값

- 도달 가능한 배치 181,440개, 최장 31번, 그런 배치 2개
- 도달 여부와 역순 쌍 개수의 홀짝이 다른 배치 0개
- 대기열에 동시에 든 최대 24,054칸
- 원형 대기열 방식 493,952바이트, 9!칸 대기열 방식 1,814,400바이트, 문자열 해시 방식 6,451,712바이트(대기열 제외)
