# GPT-6.2 — run01

cmp만 사용하여 일곱 입력에서 비교 ≤4Nlog₂N 및 정렬 성공.

## 풀이
깊이 한도 2⌊log₂N⌋, 세 값 중앙값 및 3-way 분할, 한도 소진 시 힙 정렬. 작은 쪽 먼저 재귀해 스택 깊이 제한. 적대 비교자의 일곱 번째 테스트 포함.

## 코드
### introsort_reference.c
```c
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#define N 20000
static long long calls;static int v[N],gas,solid,candidate,adv;
static int cmp(int x,int y){calls++;if(adv){if(v[x]==gas&&v[y]==gas){if(x==candidate)v[x]=solid++;else v[y]=solid++;}if(v[x]==gas)candidate=x;else if(v[y]==gas)candidate=y;x=v[x];y=v[y];}return(x>y)-(x<y);}
static void sw(int*a,int*b){int t=*a;*a=*b;*b=t;}
static void sift(int*a,int n,int i,int(*c)(int,int)){for(;;){int j=2*i+1;if(j>=n)return;if(j+1<n&&c(a[j],a[j+1])<0)j++;if(c(a[i],a[j])>=0)return;sw(a+i,a+j);i=j;}}
static void heap(int*a,int n,int(*c)(int,int)){for(int i=n/2-1;i>=0;i--)sift(a,n,i,c);for(int i=n-1;i>0;i--){sw(a,a+i);sift(a,i,0,c);}}
static void rec(int*a,int n,int depth,int(*c)(int,int)){while(n>1){if(!depth){heap(a,n,c);return;}depth--;int m=n/2;if(c(a[m],a[0])<0)sw(a+m,a);if(c(a[n-1],a[0])<0)sw(a+n-1,a);if(c(a[n-1],a[m])<0)sw(a+n-1,a+m);int pivot=a[m],l=0,i=0,r=n-1;while(i<=r){int t=c(a[i],pivot);if(t<0)sw(a+l++,a+i++);else if(t>0)sw(a+i,a+r--);else i++;}if(l<n-r-1){rec(a,l,depth,c);a+=r+1;n-=r+1;}else{rec(a+r+1,n-r-1,depth,c);n=l;}}}
void introSort(int*A,int n,int(*c)(int,int)){int d=0;for(int i=n;i>1;i/=2)d++;rec(A,n,2*d,c);}
int main(void){static int a[N];for(int k=0;k<7;k++){adv=0;for(int i=0;i<N;i++)a[i]=i+1;if(k==0){srand(123);for(int i=N-1;i>0;i--)sw(a+i,a+rand()%(i+1));}if(k==2)for(int i=0;i<N;i++)a[i]=N-i;if(k==3)for(int i=0;i<N;i++)a[i]=1;if(k==4)for(int i=0;i<N;i++)a[i]=i<N/2?i+1:N-i;if(k==5){int j=0;for(int i=1;i<N/2;i+=2){a[j++]=i;a[j++]=i+N/2;}for(int i=2;i<=N;i+=2)a[j++]=i;}if(k==6){adv=1;gas=N;solid=candidate=0;for(int i=0;i<N;i++){a[i]=i;v[i]=gas;}}calls=0;introSort(a,N,cmp);int ok=1;for(int i=1;i<N;i++)if(adv?v[a[i-1]]>v[a[i]]:a[i-1]>a[i])ok=0;printf("case %d calls %lld sorted %d limit %d\n",k+1,calls,ok,calls<=4*N*log2(N));if(!ok||calls>4*N*log2(N))return 1;}}

```

## 실제 실행 결과
### results.txt
```text
COMPILE: 0
case 1 calls 330254 sorted 1 limit 1
case 2 calls 951162 sorted 1 limit 1
case 3 calls 876610 sorted 1 limit 1
case 4 calls 20003 sorted 1 limit 1
case 5 calls 736367 sorted 1 limit 1
case 6 calls 794176 sorted 1 limit 1
case 7 calls 1051860 sorted 1 limit 1
wall=0.03 sec peak_RSS=768 KiB

PASS execution
```

판정: 통과
