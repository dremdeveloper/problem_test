#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define N 20000
static int val[N],candidate,solid,adv=1;static long long count;
static int cmp(int a,int b){count++;if(adv){if(val[a]==N&&val[b]==N){if(a==candidate)val[a]=solid++;else val[b]=solid++;}if(val[a]==N)candidate=a;else if(val[b]==N)candidate=b;a=val[a];b=val[b];}return (a>b)-(a<b);}
static void sw(int*a,int*b){int t=*a;*a=*b;*b=t;}
static void sort(int*a,int l,int r){if(l>=r)return;int m=l+(r-l)/2;if(cmp(a[m],a[l])<0)sw(a+m,a+l);if(cmp(a[r],a[l])<0)sw(a+r,a+l);if(cmp(a[r],a[m])<0)sw(a+r,a+m);sw(a+m,a+r);int i=l;for(int j=l;j<r;j++)if(cmp(a[j],a[r])<0)sw(a+i++,a+j);sw(a+i,a+r);sort(a,l,i-1);sort(a,i+1,r);}
static int qcmp(const void*a,const void*b){return cmp(*(const int*)a,*(const int*)b);}
int main(void){static int a[N],b[N];for(int i=0;i<N;i++){a[i]=i;val[i]=N;}sort(a,0,N-1);printf("adaptive comparisons %lld\n",count);for(int i=0;i<N;i++)if(val[i]==N)val[i]=solid++;for(int i=0;i<N;i++)b[i]=a[i]=val[i]+1;adv=0;count=0;sort(a,0,N-1);for(int i=0;i<N;i++)assert(a[i]==i+1);printf("fixed permutation comparisons %lld, sorted OK\n",count);assert(count>=100000000);for(int i=0;i<N;i++){a[i]=i;val[i]=N;}adv=1;solid=candidate=0;count=0;qsort(a,N,sizeof(int),qcmp);printf("library qsort adversarial comparisons %lld (implementation-dependent)\n",count);}
