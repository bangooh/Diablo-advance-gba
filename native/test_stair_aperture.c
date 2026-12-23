#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 canvas[240*160/2];
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;
 fb=canvas;initFloor();reset();
 int x=downStairX(),z=downStairZ(),visible=0;
 for(int angle=0;angle<256;angle+=8){
  px=x+sine[angle]*550/256;
  pz=z-320+sine[(angle+64)&255]*550/256;
  yaw=(angle+128)&255;cutRowActive=0;
  memset(canvas,0,sizeof canvas);clearTerrainDepth();
  drawDownStairwell(x,z,2);
  for(int y=0;y<VIEW_HEIGHT;y++)for(int u=0;u<240;u++){
   if(sceneDepth[y*240+u]==65535)continue;
   int den=planeDenominator(GROUND_Y-y);assert(den>0);
   int forward=planeForward(GROUND_Y-y,0,den);
   int side=cameraScreenRay((u-CAMERA_CENTER_X)*cameraDepthUnclamped(forward,0));
   int wx=px+((side*sine[(yaw+64)&255]+forward*sine[yaw])>>8);
   int wz=pz+((forward*sine[(yaw+64)&255]-side*sine[yaw])>>8);
   /* Pixel-centre and fixed-point projection differ at the one-pixel edge. */
   if(wx<x-DOWN_HALF_WIDTH-16||wx>x+DOWN_HALF_WIDTH+16||wz<z-DOWN_RUN-16||wz>z-64+16){
    fprintf(stderr,"underground wall leaks angle %d screen %d,%d ground %d,%d\n",angle,u,y,wx-x,wz-z);
    assert(0);
   }
   visible++;
  }
 }
 assert(visible>1000);
 printf("PASS stairwell stays inside the ground opening: 32 angles, %d pixels\n",visible);
}
