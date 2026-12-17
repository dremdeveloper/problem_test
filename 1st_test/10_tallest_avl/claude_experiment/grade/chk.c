#include "../../solution/avl_book.h"
int main(){ int a[2][20]={{13,8,18,5,11,16,20,3,7,10,12,15,17,19,2,4,6,9,14,1},{8,13,3,16,10,5,1,18,14,11,9,6,4,2,19,17,15,12,7,20}};
 for(int t=0;t<2;t++){ Node*r=NULL; rotCount=0; for(int i=0;i<20;i++) r=insert(r,a[t][i]); printf("order%d rotations=%d height(problem def)=%d\n",t,rotCount,getHeight(r)+1);} }
