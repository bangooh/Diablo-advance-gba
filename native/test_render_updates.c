#define main render_checks
#include "test_performance_render.c"
#undef main
#include <limits.h>
int main(void){
 unsigned state=123;
 for(int n=1;n<=16;n++){
  const int edge[]={INT_MIN+1,INT_MAX,-65536,65536,-1,0,1,16,17,-17};
  for(unsigned i=0;i<sizeof edge/sizeof*edge;i++)assert(wallSmallDivide(edge[i],n)==edge[i]/n);
  for(int i=0;i<100000;i++){state=state*1664525u+1013904223u;int a=(int)state;if(a==INT_MIN)a++;assert(wallSmallDivide(a,n)==a/n);}
 }
 puts("PASS exact short-span division: 1.6 million signed cases plus boundaries");
 return render_checks();
}
