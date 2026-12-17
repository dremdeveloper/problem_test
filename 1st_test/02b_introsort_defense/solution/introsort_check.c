/* 문제 02 대체안: 세 값의 중앙값 퀵 정렬(원고 A_1_3)을 인트로 정렬로 바꾸고,
   입력 7가지에서 비교 횟수가 N log2 N의 몇 배인지 잽니다.
   정렬 함수는 원소를 직접 비교하지 않고 cmp(a, b)만 씁니다(음수면 a < b).
   그래서 맥길로이(McIlroy)의 적대적 비교 함수도 같은 정렬 함수에 그대로 넣을 수 있습니다. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
typedef int (*cmp_t)(int, int);
static long long comparisons;
static void swap(int*a,int*b){int t=*a;*a=*b;*b=t;}

/* ---- 원고 코드(세 값의 중앙값 + 09장 partition) ---- */
static int partition(int A[],int left,int right,cmp_t cmp){
    int pivot=A[right],i=left-1;
    for(int j=left;j<=right-1;j++) if(cmp(A[j],pivot)<0){i++;swap(&A[i],&A[j]);}
    swap(&A[i+1],&A[right]); return i+1;}
static void med3_pivot(int A[],int left,int right,cmp_t cmp){
    int mid=left+(right-left)/2;
    if(cmp(A[mid],A[left])<0) swap(&A[mid],&A[left]);
    if(cmp(A[right],A[left])<0) swap(&A[right],&A[left]);
    if(cmp(A[right],A[mid])<0) swap(&A[right],&A[mid]);
    swap(&A[mid],&A[right]);}
static void quickSortMed3(int A[],int left,int right,cmp_t cmp){
    if(left>=right) return;
    med3_pivot(A,left,right,cmp);
    int p=partition(A,left,right,cmp);
    quickSortMed3(A,left,p-1,cmp); quickSortMed3(A,p+1,right,cmp);}

/* ---- 인트로 정렬: 남은 깊이가 0이 되면 그 구간을 힙 정렬 ---- */
static void sift_down(int A[],int i,int n,cmp_t cmp){
    for(;;){int l=2*i+1,r=l+1,g=i;
        if(l<n&&cmp(A[l],A[g])>0) g=l;
        if(r<n&&cmp(A[r],A[g])>0) g=r;
        if(g==i) return;
        swap(&A[i],&A[g]); i=g;}}
static void heapSort(int A[],int n,cmp_t cmp){
    for(int i=n/2-1;i>=0;i--) sift_down(A,i,n,cmp);
    for(int e=n-1;e>0;e--){swap(&A[0],&A[e]);sift_down(A,0,e,cmp);}}
static void introRec(int A[],int left,int right,int depth,cmp_t cmp){
    if(left>=right) return;
    if(depth==0){heapSort(A+left,right-left+1,cmp);return;}
    med3_pivot(A,left,right,cmp);
    int p=partition(A,left,right,cmp);
    introRec(A,left,p-1,depth-1,cmp); introRec(A,p+1,right,depth-1,cmp);}
static int depth_factor=2;
static void introSort(int A[],int n,cmp_t cmp){
    int lg=0; while((1<<(lg+1))<=n) lg++;   /* lg = floor(log2 n) */
    introRec(A,0,n-1,depth_factor*lg,cmp);}

/* ---- 비교 함수 ---- */
static int cmp_value(int a,int b){comparisons++;return (a>b)-(a<b);}
/* 맥길로이의 적대적 비교 함수: 배열에는 원소 번호를 넣고, 값은 비교하는 순간에 정합니다. */
static int *val,gas,nsolid,candidate;
static int cmp_adv(int x,int y){comparisons++;
    if(val[x]==gas&&val[y]==gas){ if(x==candidate) val[x]=nsolid++; else val[y]=nsolid++; }
    if(val[x]==gas) candidate=x; else if(val[y]==gas) candidate=y;
    return (val[x]>val[y])-(val[x]<val[y]);}

static unsigned long long st=12345;
static unsigned rnd(void){st^=st<<13;st^=st>>7;st^=st<<17;return (unsigned)(st>>11);}
static int sorted_by(int*A,int n,cmp_t c){long long s=comparisons;int ok=1;for(int i=1;i<n;i++) if(c(A[i-1],A[i])>0) ok=0;comparisons=s;return ok;}

static void make(int*A,int n,int kind){
    int k=n/2;
    for(int i=0;i<n;i++) A[i]=i+1;
    if(kind==0){st=12345;for(int i=n-1;i>0;i--){int j=rnd()%(i+1);swap(&A[i],&A[j]);}}
    else if(kind==2){for(int i=0;i<n;i++) A[i]=n-i;}
    else if(kind==3){for(int i=0;i<n;i++) A[i]=7;}
    else if(kind==4){for(int i=0;i<n;i++) A[i]= i<k? i+1 : n-i;}
    else if(kind==5){for(int i=1;i<=k;i++) A[i-1]=(i%2)?i:k+i-1; for(int i=k+1;i<=n;i++) A[i-1]=2*(i-k);}
}
int main(int argc,char**argv){
    int n=argc>1?atoi(argv[1]):20000; if(argc>2) depth_factor=atoi(argv[2]);
    double nlogn=n*log2(n);
    const char*nm[7]={"무작위","정렬됨","역순","모두 같은 값","올라갔다 내려감","머서 킬러 수열","적대적 비교 함수"};
    int*A=malloc(n*sizeof(int)); val=malloc(n*sizeof(int));
    printf("N=%d, N log2 N=%.0f, 깊이 한도 %d×floor(log2 N)\n",n,nlogn,depth_factor);
    printf("%-18s %14s %8s | %12s %8s\n","입력","원고 퀵 정렬","배","인트로 정렬","배");
    for(int kind=0;kind<7;kind++){
        long long q=-1,t; int ok=1;
        for(int alg=0;alg<2;alg++){
            cmp_t c=cmp_value;
            if(kind==6){c=cmp_adv;gas=n;nsolid=0;candidate=0;for(int i=0;i<n;i++){val[i]=gas;A[i]=i;}}
            else make(A,n,kind);
            comparisons=0;
            if(alg==0){ if(kind==3||kind==1||kind==2||kind==4||kind==5||kind==6||kind==0) quickSortMed3(A,0,n-1,c);} else introSort(A,n,c);
            if(!sorted_by(A,n,c)) ok=0;
            if(alg==0) q=comparisons; else t=comparisons;
        }
        printf("%-18s %14lld %8.2f | %12lld %8.2f %s\n",nm[kind],q,q/nlogn,t,t/nlogn,ok?"":"정렬 오류");
    }
}
