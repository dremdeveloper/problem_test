# 문제 05 스트레스 테스트 공장 만들기 (07장, 09장, 14장)

**유지, 조건 명시**　세 함수의 약속을 명시하고, 물어보기만 하고 답이 없던 "축소 순서에 따라 크기가 다른 반례"의 예를 찾아 넣었습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/05_stress_test_factory/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/harness05.c | 트리 생성기가 모든 모양을 같은 확률로 내는지 카이제곱 값으로 판정합니다. |
| check/tree_iface.h | 생성기가 지킬 약속(TNode, random_tree) |

```sh
gcc -O2 check/harness05.c my_tree.c -o check05 -lm
./check05
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/factory.c | 세 함수를 연결한 공장. `시드 반복수`를 줍니다. -DLIB로 컴파일하면 random_tree만 남습니다. |
| solution/insert_tree.c | 떨어져야 정상인 생성기(무작위 순서 삽입) |
| solution/minimal_sizes.py | 지우는 순서에 따라 1-최소 반례의 크기가 달라지는 예 |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

harness05는 우연히도 크기마다 약 1,000번에 한 번 실패할 수 있습니다. 실패하면 시드를 바꿔 한 번 더 돌려 보라고 안내하세요.
