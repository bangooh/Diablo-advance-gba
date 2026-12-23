#include <stdio.h>
#include <assert.h>
#define HOST_TEST
#include "main.c"
static void empty(void){for(int i=0;i<MONSTER_COUNT;i++){enemies[i]=(Enemy){0};enemies[i].corpse=1;}}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;initFloor();reset();empty();unsigned paths=0;
 for(int cell=81;cell<6319;cell+=7)if(dungeonCells[cell]==1){
  int x=(cell%80)*256+128,z=(cell/80)*256+128;
  int dx[]={256,-256,0,0},dz[]={0,0,256,-256};
  for(int d=0;d<4;d++)if(!terrainPath(x,z,x+dx[d],z+dz[d],0)){
   magicReset();px=x;pz=z;for(int s=0;s<27;s++){int id=magicList[s];if(id!=SPELL_FIREBALL&&id!=SPELL_LIGHTNING&&id!=SPELL_HOLY&&id!=SPELL_BLOOD_STAR&&id!=SPELL_BONE_SPIRIT)continue;
    magicBolts[0]=(MagicBolt){0};assert(magicBolt(id,1,10,x,z,x+dx[d]*3,z+dz[d]*3,100));
    for(int k=0;k<8;k++){magicTick();MagicBolt*b=&magicBolts[0];assert(!b->spell||terrainFits(b->x>>8,b->z>>8,0));}assert(!magicBolts[0].spell);paths++;
   }
  }
 }
 printf("PASS %u magic trajectories stop at real L1 walls\n",paths);
 reset();empty();int door=3650;px=(door%80)*256-128;pz=(door/80)*256+128;heading=64;
 yaw=heading;
 enemies[0]=(Enemy){.x=px+512,.z=pz,.health=100,.maxHealth=100};
 assert(!doorOpen(door)&&findRangedTarget(1)<0&&magicTarget(px,pz,VISIBILITY_RADIUS,1)<0);
 assert(magicTelekinesis(0,0));assert(doorOpen(door));
 assert(findRangedTarget(1)==0&&magicTarget(px,pz,VISIBILITY_RADIUS,1)==0);
 enemies[0].health=0;
 px=(door%80)*256+128;assert(!magicTelekinesis(0,0));assert(doorOpen(door));
 px-=256;assert(magicTelekinesis(0,0));assert(!doorOpen(door));
 for(int d=0;d<256;d+=16){reset();empty();heading=d;int ok=magicApply(SPELL_TELEPORT,1);if(ok)assert(canStand(px,pz));}
 puts("PASS Telekinesis operates real doors, refuses to close onto occupants; Teleport lands on legal terrain");return 0;
}
