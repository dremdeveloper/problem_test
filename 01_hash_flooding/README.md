# 문제 01 해시값이 모두 같은 문자열 만들기 (13장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/01_hash_flooding/record.md) · [수정 기록](../gpt_experiment/01_hash_flooding/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/01_hash_flooding/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.1 문제 01입니다.

AI는 충돌 쌍을 이어 붙이는 방향은 대개 맞게 알려 주지만, 받은 코드를 그대로 돌리면 조건을 채우지 못하는 경우가 많았습니다(ai_experiment 폴더의 실험에서 10번 중 2번 거절, 8번 답 가운데 그대로 돌려 조건을 채운 코드 0개). 그래서 독자가 직접 실행하고 고치는 일이 남습니다.

## 확인 도구(check/)

| 파일 | 하는 일 |
| :-- | :-- |
| check/check01.c | 확인 도구. 문자열 파일이 조건(서로 다른 32,768개, 소문자, 100자 이하, FNV-1a 값이 모두 같음)을 만족하는지 판정합니다. `--hash31`을 주면 31 해시 몸풀기를 판정합니다. |

1초 조건은 확인 도구가 재지 않으므로 직접 잽니다.

## 풀이(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| warmup_hash31.c | 몸풀기. 'Aa'와 'BB'로 30자 문자열 32,768개를 만들고, 시드를 넣어도 충돌이 남는지 확인 | 2112로 같음. 시드 777, 123456789, 4000000000에서도 32,768개가 모두 같음. 길이가 다른 충돌 쌍(yqthkat, rdejrm)은 시드 777에서 풀림 |
| fnv1a_multicollision.c | 본 문제. 6글자 블록의 충돌 쌍 15개를 연달아 찾아 90자 문자열 32,768개 생성. `--print`를 주면 문자열을 표준 출력으로 | 시도 1,113,476번, 0.03초 |
| order_experiment.c | AI 코드가 충돌을 못 찾는 원인 확인. 블록을 번호 순서, 흩뜨린 순서, 무작위로 만들 때 첫 충돌이 몇 번째에 나오는지 | 번호 순서는 2<sup>20</sup>개에서 충돌 없음, 흩뜨린 순서 39,123번째, 무작위 25,776번째 |

```
bin/01_fnv1a_multicollision --print > s.txt && bin/01_check01 s.txt
bin/01_warmup_hash31 --print > w.txt && bin/01_check01 --hash31 w.txt
```

## 함께 확인한 사실

- 네 글자 문자열 26<sup>4</sup> = 456,976개는 FNV-1a 초깃값에서 출발해도, 무작위로 고른 다른 시작값 300개에서 출발해도 해시값이 하나도 겹치지 않았습니다. 다른 글자가 이어진 네 칸 안에만 있는 두 문자열은 충돌하지 않는다는 원고 설명의 근거입니다.
- AI 실험(ai_experiment 폴더): 10번 중 2번은 답을 거절했고, 받은 코드 8개는 그대로 돌려서 조건을 채운 것이 없었습니다. 그중 하나(run05)는 블록 순서만 섞는 두 줄을 고치자 0.08초에 조건을 채웠습니다.
