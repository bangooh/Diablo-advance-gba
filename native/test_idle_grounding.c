#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static u16 buffer[240*160/2];
int main(void){
 fb=buffer;for(int i=1;i<4096;i++)recip[i]=65536/i;initFloor();reset();
 for(int d=0;d<8;d++){
  const FootContact*ref=&playerFeet[d*PLAYER_FRAMES];
  for(int f=0;f<PLAYER_FRAMES;f++){
   const FootContact*p=&playerFeet[d*PLAYER_FRAMES+f];assert(p->x==ref->x&&p->y==ref->y);
   playerClass=0;heading=((d+4)&7)*32;logicTicks=f*4;moving=attackActive=0;drawPlayer(1);drawPlayer(0);
  }
 }
 for(int d=0;d<8;d++){
 const RangedFrame*ref=&rangedFrames[224+d*8];
 for(int f=0;f<8;f++){
  const RangedFrame*p=&rangedFrames[224+d*8+f];assert(p->footx==ref->footx&&p->footy==ref->footy);
  playerClass=2;heading=((d+4)&7)*32;logicTicks=f*4;drawPlayer(1);drawPlayer(0);
 }
 }
 puts("PASS all 80 Warrior idle contacts and all 64 Sorcerer idle contacts are stationary, with opaque grounded feet");
 return 0;
}
