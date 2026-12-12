# 문제 04 회의실 배정 기준의 반례 찾기 (15장)

판단: 유지하되 구간 규칙을 명시했습니다. 회의는 [시작, 끝) 반열린 구간이고, 고를 때마다 겹치는 수를 다시 세는 규칙이라고 적었습니다. 이 규칙을 적지 않으면 AI가 준 11개짜리 반례가 닫힌 구간에서는 무너집니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/check04.c | 확인 도구. 회의 목록이 반례인지 판정합니다. 동점을 어떻게 처리해도 최적해보다 적게 고르면 반례입니다. `--static`은 처음 한 번만 세는 규칙으로 판정합니다. |
| check/greedy_rules.h | 두 규칙과 최적해 계산 |
| check/sample_11.txt | 원고 정답의 회의 11개 반례 |
| check/sample_9.txt | 처음 한 번만 세는 규칙의 회의 9개 반례 |
| solution/check_examples.c | 몸풀기 반례와 두 정답 반례를 확인합니다. |
| solution/exhaustive_search.c | 회의 N개의 모든 배치를 조사해 두 규칙의 반례 수를 셉니다. |
| solution/random_search.c | 무작위 배치 100만 개에서 반례가 얼마나 자주 나오는지 셉니다. |

## 실행

```sh
make
bin/04_check04 04_meeting_min_overlap/check/sample_11.txt           # 반례
bin/04_check04 04_meeting_min_overlap/check/sample_9.txt            # 반례 아님
bin/04_check04 --static 04_meeting_min_overlap/check/sample_9.txt   # 반례
bin/04_exhaustive_search 3 9      # 약 18초
```

## 확인한 값

- 다시 세는 규칙: 회의 9개 이하의 이어진 배치에는 반례가 없습니다(9개에서 29,752,066가지 조사).
- 처음 한 번만 세는 규칙: 회의 9개에서 처음 반례가 나옵니다(36가지).
- 무작위 배치 100만 개(회의 9~12개): 다시 세는 규칙 반례 8개, 처음 한 번만 세는 규칙 반례 198개
- 11개 반례에서 [3, 5)의 끝을 4로 바꿔 [4, 7)과 겹치게 만들면 반례가 아니게 됩니다.
