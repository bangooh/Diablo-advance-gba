#include <stdio.h>
#include <string.h>
#define HOST_TEST
#ifndef SOURCE_MAIN
#define SOURCE_MAIN "main.c"
#endif
#include SOURCE_MAIN
static u16 canvas[240*160/2];
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=canvas;initFloor();reset();
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
 const int poses[][2]={{10368,5760},{10112,6276},{10762,6026},{16768,12260},{12672,11648}};
 for(int j=0;j<5;j++)for(int dir=0;dir<256;dir+=16){
  memset(canvas,0,sizeof canvas);px=poses[j][0];pz=poses[j][1];yaw=dir;heading=yaw;floorCached=0;drawScene();
  fwrite(canvas,1,240*VIEW_HEIGHT,stdout);fwrite(sceneDepth,2,240*VIEW_HEIGHT,stdout);
 }
 return 0;
}
