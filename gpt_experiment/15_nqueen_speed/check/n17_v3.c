#define main original_main
#include "../solution/queens_work_count.c"
#undef main
int main(void){double t=omp_get_wtime();Count a=symmetry(17,4);printf("N=17 solutions=%"PRIu64" visits=%"PRIu64" threads_requested=4 seconds=%.6f\n",a.sol,a.visits,omp_get_wtime()-t);assert(a.sol==95815104);return 0;}
