# 프로젝트 17 텍스트 비교기 (13장, 14장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/17_text_diff/record.md) · [수정 기록](../gpt_experiment/17_text_diff/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/17_text_diff/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

판단: 유지하되 14장 연결 문장을 고쳤습니다. 14장의 최장 공통 부분 수열 코드는 길이만 구하므로 "14장처럼 거꾸로 따라가 변경 내역을 만든다"는 문장을 뺐습니다. 해시값이 같은 줄을 한 번 더 비교하라는 문장을 넣었습니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/check17.c | 확인 도구. 변경 내역이 빠짐없고 가장 적은 변경인지 판정합니다(마이어스 방법으로 최소 변경 수 계산). |
| check/make_test_files.c | 10만 줄 시험 파일 두 개를 만듭니다. 31 해시가 같은 줄 한 쌍을 일부러 넣습니다. |
| solution/line_diff.c | 허시버그 방식 비교기. `--hash-only`로 해시 충돌을 확인하지 않을 때 결과가 어떻게 틀리는지 볼 수 있습니다. |
| solution/check_small.py | 작은 무작위 파일 500쌍으로 line_diff를 2차원 표 최장 공통 부분 수열과 대조 |
| solution/example_old.txt, example_new.txt | 6줄짜리 예제(원고의 '6줄짜리 작은 두 파일') |

## 실행

```sh
make
bin/17_make_test_files 100000 1000 work/17_old.txt work/17_new.txt
bin/17_line_diff work/17_old.txt work/17_new.txt > work/17_diff.txt     # 약 40초
bin/17_check17 work/17_old.txt work/17_new.txt work/17_diff.txt 99324
```

1만 줄 파일은 `bin/17_make_test_files 10000 100 옛파일 새파일`로 만듭니다. 10만 줄 파일의 최장 공통 부분 수열 길이는 99,324, 1만 줄 파일은 9,932입니다.

## 확인한 값

이 환경에서 나온 값:

| 파일 | 공통 | 지움 | 추가 | 계산한 칸 | 최대 메모리 | 시간 |
| :---- | ----: | ----: | ----: | ----: | ----: | ----: |
| 1만 줄 | 9,932 | 68 | 64 | 199,864,371 | 약 11MB | 0.44초 |
| 10만 줄 | 99,324 | 676 | 661 | 19,996,438,912 | 약 25MB | 41.8초 |

`--hash-only`(해시값만 비교)로 돌리면 1만 줄 파일에서 공통 9,933, 지움 67, 추가 63이 나오고 새 파일을 되살린 결과가 달라 check17에서 실패합니다. check_small.py로 대조한 500쌍에서 불일치는 0이었습니다.

2차원 표를 쓰면 1만 줄에 약 400MB, 10만 줄에 약 40GB가 필요합니다.
