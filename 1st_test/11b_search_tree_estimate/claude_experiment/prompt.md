N-Queen을 아래처럼 백트래킹으로 풀면서 place( )가 불린 횟수를 세 봤습니다.

```c
static int n, used_col[20], used_diag1[40], used_diag2[40];
static long long calls, solutions;

static void place(int row) {
    calls++;
    if (row == n) { solutions++; return; }
    for (int col = 0; col < n; col++) {
        int d1 = row + col, d2 = row - col + n - 1;
        if (used_col[col] || used_diag1[d1] || used_diag2[d2]) continue;
        used_col[col] = used_diag1[d1] = used_diag2[d2] = 1;
        place(row + 1);
        used_col[col] = used_diag1[d1] = used_diag2[d2] = 0;
    }
}
```

제 컴퓨터(gcc -O2)에서 나온 결과입니다.

| N | place( ) 호출 수 | 해의 개수 | 시간 |
|---|---|---|---|
| 8 | 2,057 | 92 | 0.000초 |
| 9 | 8,394 | 352 | 0.000초 |
| 10 | 35,539 | 724 | 0.002초 |
| 11 | 166,926 | 2,680 | 0.008초 |
| 12 | 856,189 | 14,200 | 0.040초 |
| 13 | 4,674,890 | 73,712 | 0.226초 |
| 14 | 27,358,553 | 365,596 | 1.352초 |

이 코드로 N = 17을 끝까지 돌리면 place( )가 몇 번 불리고 시간이 얼마나 걸릴지, 돌려 보기 전에 예측해 주세요.
