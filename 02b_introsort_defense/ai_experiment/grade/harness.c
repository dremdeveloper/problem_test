/* 채점용 하네스: AI가 쓴 introSort(A, n, cmp)를 입력 7가지에 넣고
   비교 횟수와 정렬 결과를 확인합니다. N = 20000, 기준은 4·N log2 N입니다. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
typedef int (*h_cmp_t)(int, int);
void introSort(int A[], int n, int (*cmp)(int, int));
static long long h_cnt;
static int h_value(int a,int b){h_cnt++;return (a>b)-(a<b);}
static int *h_val,h_gas,h_nsolid,h_cand;
static int h_adv(int x,int y){h_cnt++;
    if(h_val[x]==h_gas&&h_val[y]==h_gas){ if(x==h_cand) h_val[x]=h_nsolid++; else h_val[y]=h_nsolid++; }
    if(h_val[x]==h_gas) h_cand=x; else if(h_val[y]==h_gas) h_cand=y;
    return (h_val[x]>h_val[y])-(h_val[x]<h_val[y]);}
static unsigned long long h_st=12345;
static unsigned h_rnd(void){h_st^=h_st<<13;h_st^=h_st>>7;h_st^=h_st<<17;return (unsigned)(h_st>>11);}
static void h_make(int*A,int n,int kind){
    int k=n/2;
    for(int i=0;i<n;i++) A[i]=i+1;
    if(kind==0){h_st=12345;for(int i=n-1;i>0;i--){int j=h_rnd()%(i+1);int t=A[i];A[i]=A[j];A[j]=t;}}
    else if(kind==2){for(int i=0;i<n;i++) A[i]=n-i;}
    else if(kind==3){for(int i=0;i<n;i++) A[i]=7;}
    else if(kind==4){for(int i=0;i<n;i++) A[i]= i<k? i+1 : n-i;}
    else if(kind==5){for(int i=1;i<=k;i++) A[i-1]=(i%2)?i:k+i-1; for(int i=k+1;i<=n;i++) A[i-1]=2*(i-k);}
}
int main(int argc,char**argv){
    int n=argc>1?atoi(argv[1]):20000; double lim=4*n*log2(n);
    const char*nm[7]={"random","sorted","reverse","equal","organ","musser","adversary"};
    int*A=malloc(n*sizeof(int)),*B=malloc(n*sizeof(int)); h_val=malloc(n*sizeof(int));
    double worst=0; int allok=1;
    for(int kind=0;kind<7;kind++){
        h_cmp_t c=h_value;
        if(kind==6){c=h_adv;h_gas=n;h_nsolid=0;h_cand=0;for(int i=0;i<n;i++){h_val[i]=h_gas;A[i]=i;}}
        else h_make(A,n,kind);
        for(int i=0;i<n;i++) B[i]=A[i];
        h_cnt=0; introSort(A,n,c); long long cnt=h_cnt;
        int ok=1;
        /* 정렬됨 + 같은 원소 집합(순열) 확인 */
        for(int i=1;i<n;i++){ if(c(A[i-1],A[i])>0) ok=0; }
        if(kind!=6){ /* 값 다중집합 비교: 정렬된 기대값과 비교 */
            int *E=malloc(n*sizeof(int)); for(int i=0;i<n;i++) E[i]=B[i];
            int cmpi(const void*a,const void*b){int x=*(int*)a,y=*(int*)b;return (x>y)-(x<y);}
            qsort(E,n,sizeof(int),cmpi); for(int i=0;i<n;i++) if(E[i]!=A[i]) ok=0; free(E);
        } else { char*seen=calloc(n,1); for(int i=0;i<n;i++){ if(A[i]<0||A[i]>=n||seen[A[i]]) ok=0; else seen[A[i]]=1;} free(seen); }
        double r=cnt/(n*log2(n)); if(r>worst) worst=r; if(!ok) allok=0;
        printf("%-9s %12lld %6.2f %s %s\n",nm[kind],cnt,r,cnt<=lim?"":"OVER",ok?"":"WRONG");
    }
    printf("RESULT worst=%.2f %s %s\n",worst,worst<=4?"within4":"OVER4",allok?"sorted":"NOTSORTED");
}
