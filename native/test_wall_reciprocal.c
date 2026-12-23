#include <assert.h>
#include <stdio.h>
#define HOST_TEST
#define WALL_RECIPROCAL_TABLE 1
#include "main.c"
int main(void){
 for(int d=1;d<1048576;d++){
  int a,b;int expected=wallReciprocalFallback(d,&a),actual=wallReciprocalQ(d,&b);
  assert(actual==expected&&a==b);
 }
 puts("PASS 1,048,575 denominators: reciprocal value and shift exactly match");
}
