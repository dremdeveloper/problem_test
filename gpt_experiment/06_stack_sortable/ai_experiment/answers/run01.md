# GPT-6.2 — run01

N=1..8 전수 확인 및 N=15 개수, 15! 전수 금지.

## 풀이
231 패턴이 있으면 큰 원소가 작은 원소 위에 막힌다. N 앞의 원소는 뒤의 모든 원소보다 작아야 하며 양쪽도 각각 정렬 가능해야 한다. 위치별 곱 합 C[n]=ΣC[k]C[n-1-k]. N=15는 9694845.

## 코드
### stack_sortable.c
```c

#include <stdio.h>
#include <assert.h>
static long long C[16];static int p[8],used[9];static long long cnt;
static void visit(int i,int n){if(i==n){int a[8],top=0,want=1;for(int j=0;j<n;j++){a[top++]=p[j];while(top&&a[top-1]==want){top--;want++;}}cnt+=!top;return;}for(int j=1;j<=n;j++)if(!used[j]){used[j]=1;p[i]=j;visit(i+1,n);used[j]=0;}}
int main(void){C[0]=1;for(int n=1;n<=15;n++)for(int k=0;k<n;k++)C[n]+=C[k]*C[n-1-k];for(int n=1;n<=8;n++){cnt=0;visit(0,n);assert(cnt==C[n]);printf("%d %lld\n",n,cnt);}printf("15 %lld\n",C[15]);assert(C[15]==9694845);}

```

### stack_sortable_verify.py
```python
import itertools,math

def ok(p):
    s=[];want=1
    for x in p:
        s.append(x)
        while s and s[-1]==want:s.pop();want+=1
    return not s
C=[1]
for n in range(1,16):C.append(sum(C[k]*C[n-1-k] for k in range(n)))
for n in range(1,9):
    brute=sum(map(ok,itertools.permutations(range(1,n+1))));assert brute==C[n];print(n,brute)
print(15,C[15],math.comb(30,15)//16)

```

## 실제 실행 결과
### c_results.txt
```text
1 1
2 2
3 5
4 14
5 42
6 132
7 429
8 1430
15 9694845
```

### results.txt
```text
1 1
2 2
3 5
4 14
5 42
6 132
7 429
8 1430
15 9694845 9694845
wall=1.74 sec peak_RSS=95384 KiB

PASS execution
```

판정: 통과
