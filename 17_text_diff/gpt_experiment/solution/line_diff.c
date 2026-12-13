#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define MAX_LINES 100000
#define MAX_BYTES 255
#define HSIZE (1u<<19)
static char lines[2][MAX_LINES][MAX_BYTES+1];
static int ids[2][MAX_LINES],cnt[2],table[HSIZE],next_id=0;
static int match_a[MAX_LINES],match_b[MAX_LINES],matches;
/* 31-polynomial hash; identical hash is not sufficient, strcmp is mandatory. */
static unsigned hash(const char*s){uint32_t h=0;while(*s)h=h*31+(unsigned char)*s++;return h;}
static void read_lines(FILE*f,int which){char tmp[MAX_BYTES+3];while(fgets(tmp,sizeof tmp,f)){size_t n=strlen(tmp);if(n&&tmp[n-1]=='\n')tmp[--n]=0;else if(!feof(f)){fprintf(stderr,"line too long\n");exit(2);}if(n>MAX_BYTES||cnt[which]>=MAX_LINES){fprintf(stderr,"input limit exceeded\n");exit(2);}int i=cnt[which]++;memcpy(lines[which][i],tmp,n+1);unsigned h=hash(tmp)&(HSIZE-1);while(table[h]){int k=table[h]-1;int a=k/MAX_LINES,b=k%MAX_LINES;if(!strcmp(lines[a][b],tmp)){ids[which][i]=ids[a][b];goto found;}h=(h+1)&(HSIZE-1);}table[h]=which*MAX_LINES+i+1;ids[which][i]=++next_id;found:; }if(ferror(f))exit(2);}
static void add_match(int a,int b){assert(matches<MAX_LINES);match_a[matches]=a;match_b[matches++]=b;}
static int *row(int l,int r,int x,int y,int reverse){int n=y-x;int *p=calloc(n+1,sizeof(int)),*q=calloc(n+1,sizeof(int));assert(p&&q);for(int i=0;i<r-l;i++){int a=ids[0][reverse?r-1-i:l+i];q[0]=0;for(int j=1;j<=n;j++){int b=ids[1][reverse?y-j:x+j-1];q[j]=a==b?p[j-1]+1:(p[j]>q[j-1]?p[j]:q[j-1]);}int*t=p;p=q;q=t;}free(q);return p;}
static void solve(int l,int r,int x,int y){while(l<r&&x<y&&ids[0][l]==ids[1][x])add_match(l++,x++);int suffix=0;while(l<r&&x<y&&ids[0][r-1]==ids[1][y-1]){r--;y--;suffix++;}if(l<r&&x<y){if(r-l==1){for(int j=x;j<y;j++)if(ids[0][l]==ids[1][j]){add_match(l,j);break;}}else{int m=l+(r-l)/2,k=0,n=y-x;int *a=row(l,m,x,y,0),*b=row(m,r,x,y,1);for(int j=1;j<=n;j++)if(a[j]+b[n-j]>a[k]+b[n-k])k=j;free(a);free(b);solve(l,m,x,x+k);solve(m,r,x+k,y);}}for(int i=0;i<suffix;i++)add_match(r+i,y+i);}
static void emit(char c,int f,int i){printf("%c%s\n",c,lines[f][i]);}
int main(int argc,char**argv){if(argc!=3){fprintf(stderr,"usage: %s old new\n",argv[0]);return 2;}for(int f=0;f<2;f++){FILE*in=fopen(argv[f+1],"rb");if(!in){perror(argv[f+1]);return 2;}read_lines(in,f);fclose(in);}solve(0,cnt[0],0,cnt[1]);int a=0,b=0;for(int k=0;k<matches;k++){while(a<match_a[k])emit('-',0,a++);while(b<match_b[k])emit('+',1,b++);assert(!strcmp(lines[0][a],lines[1][b]));emit(' ',0,a++);b++;}while(a<cnt[0])emit('-',0,a++);while(b<cnt[1])emit('+',1,b++);fprintf(stderr,"LCS=%d removed=%d added=%d\n",matches,cnt[0]-matches,cnt[1]-matches);return ferror(stdout)?2:0;}
