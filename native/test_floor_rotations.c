#include <assert.h>
#include <stdio.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static u16 buffer[240*160/2];
int main(void){
 assert(CAMERA_CENTER_X==120);
 assert(CAMERA_PITCH_Y==669&&CAMERA_PITCH_Z==743&&CAMERA_PLAYER_DEPTH==686);
 assert(planeDenominator(GROUND_Y+40)>0&&planeDenominator(GROUND_Y+41)<0);
 int sixTiles=6*256;
 assert(GROUND_Y-cameraScreenOffset(cameraRise(sixTiles,0),cameraDepth(sixTiles,0))==14);
 puts("PASS 42-degree camera puts the horizon near (120,-40) and the six-tile crossline at row 14");

 fb=buffer;initFloor();unsigned cases=0;
 for(yaw=0;yaw<256;yaw++){
  updateFloorGeometry();int sn=sine[yaw],cs=sine[(yaw+64)&255],samples=0;
  for(int y=floorFirst;y<floorLast;y++){
   FloorRow*r=&floorRows[y];if(r->start>=r->end)continue;
   int side=r->side+r->step*r->start,frac=side&255;
   int wxn=(side>>8)*cs+r->fw*sn,wzn=r->fw*cs-(side>>8)*sn;
   int whole=r->step>>8,part=r->step&255,du=whole*cs,dv=-whole*sn;
   for(int x=r->start;x<r->end;x++){
    unsigned expected=(unsigned short)(wxn>>8)|((unsigned)(unsigned short)(wzn>>8)<<16);
    assert(floorOffsets[floorOffsetRow[y]+x-r->start]==expected);
    int floorX=(wxn>>8)+FLOOR_GRID_MARGIN*256;
    int floorZ=(wzn>>8)+FLOOR_GRID_MARGIN*256;
    assert((unsigned)floorX<16*256-255&&(unsigned)floorZ<16*256-255);
    wxn+=du;wzn+=dv;frac+=part;if(frac>=256){frac-=256;wxn+=cs;wzn-=sn;}
    samples++;cases++;
   }
  }
  assert(samples==FLOOR_ROTATION_SAMPLES);
 }
 printf("PASS %u floor coordinates, every sample at all 256 angles, match the integer DDA and stay inside the tile cache at all sub-tile positions\n",cases);
 return 0;
}
