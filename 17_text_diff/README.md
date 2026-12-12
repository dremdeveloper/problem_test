# 프로젝트 17 텍스트 비교기 (13장, 14장)

판단: 유지하되 14장 연결 문장을 고쳤습니다. 14장의 최장 공통 부분 수열 코드는 길이만 구하므로 "14장처럼 거꾸로 따라가 변경 내역을 만든다"는 문장을 뺐습니다. 해시값이 같은 줄을 한 번 더 비교하라는 문장을 넣었습니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/check17.c | 확인 도구. 변경 내역이 빠짐없고 가장 적은 변경인지 판정합니다(마이어스 방법으로 최소 변경 수 계산). |
| check/make_test_files.c | 10만 줄 시험 파일 두 개를 만듭니다. 31 해시가 같은 줄 한 쌍을 일부러 넣습니다. |
| solution/line_diff.c | 허시버그 방식 비교기. `--hash-only`로 해시 충돌을 확인하지 않을 때 결과가 어떻게 틀리는지 볼 수 있습니다. |
| solution/example_old.txt, example_new.txt | 작은 예 |

## 실행

```sh
make
bin/17_make_test_files 100000 1000 work/17_old.txt work/17_new.txt
bin/17_line_diff work/17_old.txt work/17_new.txt > work/17_diff.txt     # 약 40초
bin/17_check17 work/17_old.txt work/17_new.txt work/17_diff.txt 99324
```

## 확인한 값

- 10만 줄 두 파일: 41.3초, 최대 메모리 약 24.9MB, check17 판정 0.05초
- 2차원 표를 쓰면 1만 줄에 약 400MB, 10만 줄에 약 40GB
