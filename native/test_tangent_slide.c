#include <assert.h>
#include <stdio.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static void clear(void){for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){0};}
int main(void){
 clear();px=7212;pz=9334;fx=1846458;fz=2389632;yaw=252;playerHealth=66;
 Enemy*m=&enemies[4];m->x=7079;m->z=9305;m->health=64;m->type=4;m->wait=255;
 int startX=px,startZ=pz;
 for(int n=0;n<120;n++){
  update(274,160);assert(distanceSq(px,pz,m->x,m->z)>=135*135);
 }
 assert(distanceSq(px,pz,startX,startZ)>256*256);printf("PASS saved Scavenger contact: down-left escapes (%d,%d) without crossing its collision circle\n",px-startX,pz-startZ);
 clear();m=&enemies[0];m->x=START_X;m->z=START_Z;m->health=64;
 int oldx=(m->x+135)*256,oldz=m->z*256;fx=oldx;fz=oldz;
 assert(!slideAroundMonster(oldx-1024,oldz,oldx,oldz));assert(fx==oldx&&fz==oldz);
 puts("PASS direct head-on input remains blocked; tangent sliding does not pass through living actors");
 for(int angle=0;angle<256;angle+=4){
  oldx=m->x*256+sine[angle]*136;oldz=m->z*256+sine[(angle+64)&255]*136;
  int vx=-sine[angle]*3+sine[(angle+64)&255]*2,vz=-sine[(angle+64)&255]*3-sine[angle]*2;
  if(slideAroundMonster(oldx+vx,oldz+vz,oldx,oldz))assert(canStandFrom(fx>>8,fz>>8,oldx>>8,oldz>>8));
 }
 puts("PASS glancing contacts around the full circle always satisfy normal collision validation");
 return 0;
}
