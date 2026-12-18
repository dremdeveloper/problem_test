# 프로젝트 16 100만 교차로 길찾기 엔진 (08장, 10장, 11장)

**유지, 조건 명시, 도구 보강**　A* 실험의 교차로와 도시를 정해 두어 누구나 정답의 값을 다시 얻을 수 있게 했습니다.

[최종 문제와 정답](problem.md) · [2차 판정과 수정 전후](record.md) · [전체 판정표](../criteria_and_verdicts.md) · [1차 기록](../../1st_test/16_dijkstra_1m/README.md)

AI 활용 방식: 검증형. 원고는 [appendix_final.md](../appendix_final.md)에 있습니다.

**AI 독립 실험(10번)**　첫 제출 통과 10/10. 자세한 내용은 [claude_experiment/summary.md](claude_experiment/summary.md)에 있습니다.

## 확인 도구(check/)

| 파일 | 내용 |
| :---- | :---- |
| check/check16.c | 경로가 이어져 있고 최단인지 검사합니다. |
| check/city16.h | 표준 도시를 만드는 코드. 2차에서 가장 짧은 도로 시간을 바꿀 수 있게 했습니다. 표준 도시는 1차와 같습니다. |
| check/gen16.c | 도시를 파일로 씁니다. `gen16 1000 50`은 도로 시간 50~100인 도시 |

```sh
gcc -O2 check/gen16.c -o gen16 && ./gen16 > city16.txt
gcc -O2 check/check16.c -o check16 && ./check16 my_path.txt
./gen16 1000 50 > city50.txt
./check16 my_path50.txt 250 250 750 750 1000 50
```

## 풀이(solution/)

| 파일 | 하는 일 |
| :---- | :---- |
| solution/engine.c | 경로 찾기(`path`), 크기별 측정(`stats`), A* 비교(`astar`) |

2nd_test 폴더에서 `make`를 실행하면 모두 bin/에 빌드됩니다.

## 남은 한계

배열 방식의 100만 정점 측정(507초)은 1차 기록이며 2차에서는 2초에 중단했습니다.
