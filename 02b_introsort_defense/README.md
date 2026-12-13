# 문제 02 최악의 입력에도 무너지지 않는 퀵 정렬 (09장)

**채택**　지정 입력의 비교 횟수와 일반적인 최악 시간 보장을 따로 평가합니다.

[최종 문제와 정답](problem.md) · [최종 판단과 근거](record.md) · [전체 판단표](../COMPARISON.md)

| 실험 | 확인한 내용 |
|---|---|
| [기존 Claude](claude_experiment/summary.md) | Claude 답 10개는 N=20,000의 일곱 입력에서 정렬과 비교 횟수 기준을 모두 충족했습니다. 원안과 달리 10회 모두 답을 받았습니다. |
| [GPT 통합 결과](gpt_experiment/summary.md) | GPT는 깊이 제한에 닿으면 힙 정렬로 전환했습니다. V3는 비교자 방향, 중복 키, 빈 배열을 포함한 경계 조건과 원소 보존을 점검했습니다. |
| [추가 대조](gpt_experiment/check/cross_check.log) | GPT의 introSort를 원본 harness02에 연결했습니다. 일곱 입력을 통과했고 최대 1,051,860회로 한도 1,143,017회 안에 들었습니다. |

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.1 문제 02입니다.

원고 초안의 문제 02는 세 값의 중앙값 퀵 정렬을 무너뜨리는 킬러 입력을 AI와 함께 만드는 문제였습니다. 한 AI에게 10번 물었더니 10번 모두 안전 장치가 답을 막아, AI와 일하는 단계 자체가 진행되지 않았습니다. 그래서 같은 코드(A_1_3)를 인트로 정렬로 지키는 문제로 바꾸고, 적대적 입력은 확인 도구 안에 넣어 독자가 AI에게 받을 필요가 없게 했습니다.

## 확인 도구(check/)

| 파일 | 하는 일 |
| :---- | :---- |
| harness02.c | 독자의 `void introSort(int A[], int n, int (*cmp)(int, int))`를 일곱 가지 입력(무작위, 정렬됨, 역순, 모두 같은 값, 올라갔다 내려감, 머서의 킬러 수열, 맥길로이의 적대적 비교 함수)에 넣어, 정렬 결과와 비교 횟수가 4 × N log₂N 이하인지 검사합니다. |

```
gcc -O2 check/harness02.c my_introsort.c -o check02 -lm
./check02            # N = 20,000
./check02 100000     # N = 100,000으로 한 번 더
```

my_introsort.c에는 main 없이 introSort( )만 둡니다. 7번 입력은 배열에 원소 번호를 넣고 값은 비교하는 순간에 정하므로, cmp를 거치지 않고 원소를 직접 비교하는 코드는 정렬 결과가 틀려 실패로 나옵니다.
## 풀이와 실험(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| introsort_reference.c | 풀이. 깊이 한도 DEPTH_FACTOR × ⌊log₂N⌋(기본 2) | harness02로 가장 나쁜 입력 3.72배, 통과. 한도 1배는 2.74배로 통과, 4배는 5.66배로 실패 |
| introsort_check.c | 정답 확인의 표. A_1_3과 인트로 정렬을 일곱 입력에 나란히 | 적대적 비교 함수 100,030,000 대 1,061,802 |
| med3_attack.c | 본문 숫자 확인. 무작위 평균, 머서 수열, 적대적 비교 함수, glibc qsort( ), 인트로 정렬 | 무작위 20번 평균 323,517, 머서 25,255,919, 적대적 100,030,000, qsort( ) 1.02배 |
| book_quicksort.c | 본문 첫 문단 확인. 09장 퀵 정렬에 정렬된 입력(최적화 없이 컴파일) | 10만 개 무작위 0.009초, 정렬됨 12.35초, 30만 개는 비정상 종료. 스택 1MB에서는 2만 개 0.425초, 3만 개 비정상 종료 |

```
make bin/02_check02 && bin/02_check02
bin/02_check02_depth1 ; bin/02_check02_depth4
bin/02_book_quicksort 100000 1
(ulimit -s 1024; bin/02_book_quicksort 30000 1)
```

med3_attack.c와 book_quicksort.c는 원래 문제 폴더 [02_quicksort_killer/solution/](../02_quicksort_killer/solution/)에 있습니다.
