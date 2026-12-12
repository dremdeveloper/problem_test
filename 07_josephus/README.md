# 문제 07 요세푸스 문제의 생존자 (04장)

판단: 유지했습니다. AI가 O(K log N) 방법을 바로 알려 주는 경우가 많아(ai_experiment 폴더의 실험 10번 모두, 403개 대조 불일치 0) 활동을 O(N) 점화식과의 대조로 정했고, 정답이 하나로 정해지도록 입력 파일과 정답 파일을 두었습니다. AI 활용 방식은 검증형입니다.

## 폴더 내용

| 파일 | 하는 일 |
| :-- | :-- |
| check/in07.txt | N, K 쌍 12개(N ≤ 10<sup>18</sup>, K ≤ 100) |
| check/ans07.txt | 생존자 번호 |
| solution/josephus.c | O(N) 점화식과 빠른 점화식을 대조하고 N = 10<sup>18</sup>을 계산합니다. |
| solution/josephus_answer.c | 답안 프로그램 |

## 실행

```sh
make
bin/07_josephus_answer < 07_josephus/check/in07.txt > work/07.txt
diff work/07.txt 07_josephus/check/ans07.txt && echo 통과
bin/07_josephus
```

## 확인한 값

- K = 3, N = 10<sup>18</sup>: 774,011,304,974,515,843번(0.000001초)
- O(N) 점화식은 N = 10<sup>9</sup>에 5.44초라서 10<sup>18</sup>에는 약 172년이 걸립니다.
- 번호를 int로 계산하면 N = 10<sup>18</sup>에서 -1486618624처럼 넘침이 일어납니다.
