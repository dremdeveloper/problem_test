# 프로젝트 17 텍스트 비교기 (13장, 14장)

**유지, 오류 수정**　그대로 치면 돌지 않던 명령과 사실과 다른 도구 설명을 고치고, 6줄 예제의 정답 표를 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/17_text_diff/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 9/10 (1번은 헤더 한 줄 누락으로 컴파일 실패, 넣으면 통과). 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/check17.c | 두 파일이 복원되는지, 변경 수가 가장 적은지 검사합니다. |
| check/example_new.txt | 손으로 추적할 6줄 예제(새 파일) |
| check/example_old.txt | 손으로 추적할 6줄 예제(원래 파일) |
| check/make_test_files.c | 시험 파일 두 개를 만듭니다. 인자는 `줄수 고칠횟수 옛파일 새파일` |

```sh
gcc -O2 check/make_test_files.c -o make_test_files
gcc -O2 check/check17.c -o check17
./make_test_files 10000 100 old.txt new.txt
./my_diff old.txt new.txt > diff.txt
./check17 old.txt new.txt diff.txt
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/diff.c | 허시버그 방식 비교기. -DHASHONLY, -DGREEDY는 일부러 넣은 오류 |
| solution/stress.py | 작은 파일 1,000쌍과 특수 입력 일곱 가지 대조 |
| solution/trace6.py | 6줄 예제의 가운데 지점 표 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

바뀐 줄이 수만 줄인 파일은 check17도 오래 걸립니다. 그런 파일은 네 번째 인자로 공통 줄 수를 넣어 줍니다.
