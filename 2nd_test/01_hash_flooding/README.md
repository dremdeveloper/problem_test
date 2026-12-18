# 문제 01 해시값이 모두 같은 문자열 만들기 (13장)

**유지, 설명 보강**　답에 예상값과 실측값이 없던 활동을 숫자로 채우고, 막는 방법까지 다루게 했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/01_hash_flooding/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　실험하지 않음(첫 시도가 자동 안전 검사로 중단). 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/check01.c | 문자열 파일 검사기. 2차에서 서로 다른 해시값의 수를 출력하게 고쳤습니다. |

```sh
gcc -O2 check/check01.c -o check01
./check01 --hash31 warm.txt
./check01 fnv.txt
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/collide.c | 두 문자열 파일을 만들고, 시도 횟수와 시간, 초깃값을 바꿨을 때의 해시값 가짓수를 출력합니다. |
| solution/seed_pair.py | 길이가 다른 충돌 쌍이 초깃값을 바꾸면 갈라지는 예를 계산합니다. |
| solution/short_blocks.c | 3~5글자 문자열을 전부 해시해 겹친 값이 몇 개인지 셉니다. |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

일부 AI 서비스는 해시 충돌 요청을 거절할 수 있습니다(1차 실험에서 열 번 중 두 번). 거절당하면 코드 대신 "같은 상태로 끝나는 두 블록을 이어 붙이면 왜 2의 거듭제곱이 되는지"를 물어보라고 안내하면 됩니다.
