# 문제 07 요세푸스 문제의 생존자 (04장)

**실험 비교**　[Claude 응답 분석](ai_experiment/summary.md) · [GPT 풀이](../gpt_experiment/07_josephus/record.md) · [수정 기록](../gpt_experiment/07_josephus/ai_experiment/summary_v2.md) · [검증 10개 그룹](../gpt_experiment/07_josephus/ai_experiment/validation_v3/summary.md) · [전체 비교표](../COMPARISON.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)의 A.2 문제 07입니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| in07.txt | 'N K' 605줄. N = 1~100과 K = 2~5의 모든 조합(400줄), 무작위 200줄, 10<sup>18</sup> 규모 5줄 |
| ans07.txt | 줄마다 생존자 번호(1부터) |
| make_tests07.py | 두 파일을 다시 만드는 스크립트. 답은 『구체수학Concrete Mathematics』 3.3절의 식 J = qN + 1 − D로 계산합니다. D는 1에서 시작해 D ← ⌈qD / (q − 1)⌉를 되풀이하다가 (q − 1)N보다 처음 커진 값입니다. N = 1~100에서는 사람을 한 명씩 빼는 시뮬레이션과 대조합니다. 풀이 코드의 방법과 일부러 다른 방법을 썼습니다. |

```
./내프로그램 < check/in07.txt > my07.txt
diff my07.txt check/ans07.txt && echo 통과
```

## 풀이(solution/)

| 파일 | 하는 일 | 이 환경에서 나온 값 |
| :---- | :---- | :---- |
| josephus.c | O(N) 점화식, O(K log N) 점화식, K = 2 표, 큰 N | K = 3, N = 10<sup>18</sup>의 생존자 774,011,304,974,515,843. O(N) 점화식으로 N = 10억에 5.5초 안팎(10<sup>18</sup>이면 170년이 넘음). 10<sup>18</sup>을 int에 넣으면 −1,486,618,624가 됨 |
| josephus_answer.c | 채점 형식 풀이(O(K log N)) | ans07.txt와 같음 |

AI 실험(ai_experiment 폴더)에서 받은 코드 10개를 이 확인 데이터와 다른 공식으로 다시 대조했을 때, 404개 입력에서 불일치는 없었습니다.
