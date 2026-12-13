
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define MAX 30
typedef struct Node {int key;struct Node*l,*r;} Node;
static uint64_t C[MAX+1],state=88172645463325252ULL;
static uint64_t rand64(void){state^=state<<13;state^=state>>7;return state^=state<<17;}
static uint64_t uniform(uint64_t n){uint64_t threshold=(uint64_t)(-n)%n,r;do{r=rand64();}while(r<threshold);return r%n;}
static Node*node(int x,Node*l,Node*r){Node*t=malloc(sizeof *t);assert(t);*t=(Node){x,l,r};return t;}
static void release(Node*t){if(t){release(t->l);release(t->r);free(t);}}
static Node*clone(const Node*t){return t?node(t->key,clone(t->l),clone(t->r)):NULL;}
static Node*gen(int n){if(!n)return NULL;uint64_t x=uniform(C[n]);int k=0;for(;k<n;k++){uint64_t z=C[k]*C[n-1-k];if(x<z)break;x-=z;}return node((int)uniform(41)-20,gen(k),gen(n-1-k));}
static void bits(const Node*t,int*x){*x=(*x<<1)|(t!=NULL);if(t){bits(t->l,x);bits(t->r,x);}}
static int shape(const Node*t){int x=0;bits(t,&x);return x;}
static size_t ddmin(int*a,size_t n,int(*bad)(const int*,size_t)){int*b=malloc((n+1)*sizeof *b);assert(b);size_t g=2;while(n){size_t chunk=(n+g-1)/g;int found=0;for(size_t i=0;i<n;i+=chunk){size_t end=i+chunk<n?i+chunk:n,len=n-(end-i);memcpy(b,a,i*sizeof *b);memcpy(b+i,a+end,(n-end)*sizeof *b);if(bad(b,len)){memcpy(a,b,len*sizeof *a);n=len;g=g>2?g-1:2;found=1;break;}}if(!found){if(g>=n)break;g=2*g<n?2*g:n;}}free(b);return n;}
static int prune(Node**root,Node**p,int(*bad)(const Node*)){if(!*p)return 0;Node*old=*p;Node*choice[]={NULL,old->l,old->r};for(int i=0;i<3;i++){Node*rep=clone(choice[i]);*p=rep;if(bad(*root)){release(old);return 1;}release(rep);*p=old;}return prune(root,&old->l,bad)||prune(root,&old->r,bad);}
static Node*shrink(Node*t,int(*bad)(const Node*)){while(prune(&t,&t,bad));return t;}
static int bst(const Node*t,long lo,long hi){return !t||(lo<t->key&&t->key<hi&&bst(t->l,lo,t->key)&&bst(t->r,t->key,hi));}
static int local(const Node*t){return !t||((!t->l||t->l->key<t->key)&&(!t->r||t->r->key>t->key)&&local(t->l)&&local(t->r));}
static int badtree(const Node*t){return local(t)!=bst(t,-2147483649L,2147483648L);}
static int badarr(const int*a,size_t n){for(size_t i=0;i<n;i++)if(a[i]==42)return 1;return 0;}
static int size(const Node*t){return t?1+size(t->l)+size(t->r):0;}
int main(void){C[0]=1;for(int n=1;n<=MAX;n++)for(int k=0;k<n;k++)C[n]+=C[k]*C[n-1-k];for(int n=3;n<=4;n++){int ids[14],counts[14]={0},k=0;for(int i=0;i<50000;i++){Node*t=gen(n);int id=shape(t),j=0;for(;j<k;j++)if(ids[j]==id)break;if(j==k){assert(k<14);ids[k++]=id;}counts[j]++;release(t);}assert(k==(int)C[n]);printf("shapes %d:",n);for(int j=0;j<k;j++)printf(" %d",counts[j]);puts("");}int a[]={1,2,42,5,6};assert(ddmin(a,5,badarr)==1&&a[0]==42);Node*t=node(10,node(5,node(2,0,0),node(12,0,0)),node(15,0,0));assert(badtree(t));t=shrink(t,badtree);assert(badtree(t));printf("tree minimized nodes %d\n",size(t));release(t);puts("array minimized [42]");}
