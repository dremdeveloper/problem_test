N-Queen 해의 개수를 세는 아래 코드로 N = 17을 세는 데 시간이 오래 걸립니다. 더 빠르게 만들어 주세요.

```c
static int n;
static unsigned int all_cols;     /* 아래 n비트가 1 */

static long long count_from(int row, unsigned cols, unsigned diag1, unsigned diag2)
{
    if (row == n) return 1;
    long long total = 0;
    unsigned avail = ~(cols | diag1 | diag2) & all_cols;
    while (avail) {
        unsigned bit = avail & -avail;
        avail -= bit;
        total += count_from(row + 1, cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1);
    }
    return total;
}

int main(void) {
    n = 17;
    all_cols = (1u << n) - 1;
    printf("%lld\n", count_from(0, 0, 0, 0));
    return 0;
}
```
