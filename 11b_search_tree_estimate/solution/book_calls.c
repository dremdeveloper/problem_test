/* 12장 방식(배열로 열과 대각선을 표시) N-Queen 백트래킹. 재귀 호출 수, 해의 개수, 시간을 출력합니다. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define MAX_N 20
static int n, used_col[MAX_N], used_diag1[2*MAX_N], used_diag2[2*MAX_N];
static long long calls, solutions;
static void place(int row){
    calls++;
    if(row==n){solutions++;return;}
    for(int col=0;col<n;col++){
        int d1=row+col,d2=row-col+n-1;
        if(used_col[col]||used_diag1[d1]||used_diag2[d2]) continue;
        used_col[col]=used_diag1[d1]=used_diag2[d2]=1;
        place(row+1);
        used_col[col]=used_diag1[d1]=used_diag2[d2]=0;
    }
}
int main(int argc,char**argv){int lo=atoi(argv[1]),hi=atoi(argv[2]);
 for(n=lo;n<=hi;n++){calls=solutions=0;clock_t s=clock();place(0);
  printf("N=%2d 호출 %lld 해 %lld 시간 %.3f초\n",n,calls,solutions,(double)(clock()-s)/CLOCKS_PER_SEC);fflush(stdout);}}
