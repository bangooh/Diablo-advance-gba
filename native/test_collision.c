#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static void empty(void){memset(enemies,0,sizeof(enemies));playerHealth=70;prevKeys=attackActive=flash=0;logicRemainder=0;}
int main(void){
 setbuf(stdout,NULL);int x=17489,z=6649;empty();px=x;pz=z;fx=4477418;fz=1702338;yaw=194;heading=34;
 enemies[7].x=17580;enemies[7].z=6722;enemies[7].health=192;enemies[7].type=1;
 assert(distanceSq(x,z,enemies[7].x,enemies[7].z)==13610);
 assert(!canStandFrom(x+5,z,x,z));assert(canStandFrom(x+5,z-6,x,z));
 for(int n=0;n<32;n++){logicRemainder=0;update(256,160);}
 assert(px!=x||pz!=z);assert(distanceSq(px,pz,enemies[7].x,enemies[7].z)>=135*135);
 printf("PASS saved-state overlap recovery: down-left moves (%d,%d), leaves the 135-unit collision circle\n",px-x,pz-z);
 empty();enemies[0].x=x+140;enemies[0].z=z;enemies[0].health=192;
 assert(!canStandFrom(x+10,z,x,z));assert(canStandFrom(x-10,z,x,z));
 enemies[0].x=x+100;assert(!canStandFrom(x+1,z,x,z));assert(canStandFrom(x-1,z,x,z));
 assert(!canStandFrom(63,z,x,z));enemies[0].health=0;assert(canStandFrom(x+100,z,x,z));
 puts("PASS normal blocking, no deeper overlap, map edge and corpse pass-through");
 empty();px=x-40;pz=z;Enemy*m=&enemies[0];m->x=x+370;m->z=z;m->type=2;m->health=m->maxHealth=192;
 assert(startWalk(0,192));assert(m->toX==x+114);px=x;
 for(int n=0;n<16;n++){monstersTick();assert(distanceSq(m->x,m->z,px,pz)>=150*150);}
 assert(m->x>x+135);puts("PASS moving monster rechecks a player who moved after its step was planned");
 return 0;
}
