#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 canvas[240*160/2];
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=canvas;initFloor();reset();
 for(yaw=0;yaw<256;yaw++){
#ifndef FLOOR_FAST_BANK
  updateFloorGeometry();
#endif
  for(int y=floorFirst;y<floorLast;y+=1){if(y%TERRAIN_YSTEP)continue;
   for(int x=floorRows[y].start;x<floorRows[y].end;x+=TERRAIN_XSTEP)
    assert(floorOffsetAt(y,x)==floorOriginalOffset(y,x));
  }
 }
 puts("PASS all 256 yaws preserve exact original floor sample coordinates");
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
 const int poses[][3]={{10368,5760,128},{10112,6276,128},{10762,6026,160},{16768,12260,128},{12672,11648,176}};
 for(unsigned j=0;j<sizeof poses/sizeof*poses;j++)for(int dir=0;dir<256;dir+=16){
  px=poses[j][0];pz=poses[j][1];yaw=dir;heading=yaw;floorCached=0;drawScene();
#if TERRAIN_XSTEP>1
  for(int y=0;y<VIEW_HEIGHT;y+=TERRAIN_YSTEP)for(int x=0;x<240;x+=2){
   assert(sceneDepth[y*240+x]==sceneDepth[y*240+x+1]);
   if(TERRAIN_YSTEP==2)assert(sceneDepth[(y+1)*240+x]==sceneDepth[y*240+x]);
  }
#endif
 }
 puts("PASS 80 terrain/door/stair views, expanded actor depth remains consistent");
 wallTextureWrap=1;assert(wallTexel(masonryTextures[0][0],33<<16,10<<16)==wallTexel(masonryTextures[0][0],1<<16,10<<16));wallTextureWrap=0;
 puts("PASS merged walls repeat material instead of stretching it");
}
