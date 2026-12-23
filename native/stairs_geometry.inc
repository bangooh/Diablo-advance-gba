#include "stair_surfaces.inc"
#include "stair_well.inc"
/* Reconstructed from the L1 stair minisets. No isometric art is projected
 * onto a flat floor: treads, risers, curved landing and masonry are separate. */
static ROM_CODE void environmentBox(int x,int z,int halfWidth,int halfDepth,int low,int high,int shade){
 int side=shade<13?shade+2:15;
 /* Use the camera eye, not the hero: the original hero-based rejection
  * was what removed visible side walls near the player. */
 const int norm=CAMERA_EYE_NORM;
 const int eyeBack=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT+norm/2)/norm;
 const int eyeHeight=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y*CAMERA_PITCH_UNIT+norm/2)/norm;
 int eyeX=px-((sine[yaw]*eyeBack)>>8),eyeZ=pz-((sine[(yaw+64)&255]*eyeBack)>>8);
 if(eyeHeight>=high)stairTop(x-halfWidth,z-halfDepth,x+halfWidth,z+halfDepth,high,shade,18);
 if(eyeX<=x-halfWidth)stairSurface(x-halfWidth,z-halfDepth,x-halfWidth,z+halfDepth,low,high,side,17);
 if(eyeX>=x+halfWidth)stairSurface(x+halfWidth,z+halfDepth,x+halfWidth,z-halfDepth,low,high,side,17);
 if(eyeZ<=z-halfDepth)stairSurface(x+halfWidth,z-halfDepth,x-halfWidth,z-halfDepth,low,high,side,17);
 if(eyeZ>=z+halfDepth)stairSurface(x-halfWidth,z+halfDepth,x+halfWidth,z+halfDepth,low,high,side,17);
}
static ROM_CODE int environmentShade(int x,int z,int reach){
 int dx=absi(x-px)-reach,dz=absi(z-pz)-reach;if(dx<0)dx=0;if(dz<0)dz=0;
 int distance=root(dx*dx+dz*dz);if(distance>=VISIBILITY_RADIUS)return -1;
 /* A large stair's center can be in a solid tile while its entrance is
  * visible. Cull by the footprint; wall depth resolves hidden fragments. */
 int center=root(distanceSq(px,pz,x,z));int shade=divi(center*15,VISIBILITY_RADIUS);
 return shade>14?14:shade;
}
static ROM_CODE void drawUpStaircase(int x,int z,int shade){
 const int eyeBack=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT/
  (CAMERA_EYE_NORM);
 const int eyeHeight=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y*CAMERA_PITCH_UNIT/
  (CAMERA_EYE_NORM);
 int eyeX=px-((sine[yaw]*eyeBack)>>8),eyeZ=pz-((sine[(yaw+64)&255]*eyeBack)>>8);
 /* Distance LOD: fewer landing segments and wider flight steps as the
  * stair recedes (it is small and dark there). */
 const int far=distanceSq(px,pz,x,z);
 const int rings=5,segments=far>1100*1100?3:far>768*768?4:far>560*560?6:8;
 int side=shade<13?shade+2:15;
 for(int step=0;step<rings;step++){
  int outer=UP_RADIUS-step*42,inner=step==rings-1?0:outer-42;
  int low=step*24,top=low+24;
  for(int j=0;j<segments;j++){
   int a=j*128/segments,b=(j+1)*128/segments;
   int ax=x+sine[(a+64)&255]*outer/256,az=z+sine[a]*outer/256;
   int bx=x+sine[(b+64)&255]*outer/256,bz=z+sine[b]*outer/256;
   int cx=x+sine[(b+64)&255]*inner/256,cz=z+sine[b]*inner/256;
   int dx=x+sine[(a+64)&255]*inner/256,dz=z+sine[a]*inner/256;
   if((eyeX-(ax+bx)/2)*((ax+bx)/2-x)+(eyeZ-(az+bz)/2)*((az+bz)/2-z)>0)
    stairSurface(ax,az,bx,bz,low,top,side,17);
   StairVertex tread[4]={{ax,top,az,0,0},{bx,top,bz,32,0},
                         {cx,top,cz,32,80},{dx,top,dz,0,80}};
   stairPolygon(tread,shade,18);
  }
  stairSurface(x-outer,z,x-inner,z,0,top,side,17);
  stairSurface(x+inner,z,x+outer,z,0,top,side,17);
 }
 int treadStep=far>1300*1300?3:far>768*768?2:1;
 for(int i=0;i<11;i+=treadStep){
  int n=i+treadStep>11?11-i:treadStep;
  int front=z-i*70,back=front-n*70,top=120+(i+n)*40;
  if(eyeHeight>=top)stairTop(x-UP_HALF_WIDTH,back,x+UP_HALF_WIDTH,front,top,shade,18);
  if(eyeZ>=front)stairSurface(x-UP_HALF_WIDTH,front,x+UP_HALF_WIDTH,front,top-n*40,top,side,17);
 }
 /* Solid side returns close every view, including the back of the flight. */
 environmentBox(x-UP_HALF_WIDTH-STAIR_WALL/2,z-UP_RUN/2,STAIR_WALL/2,UP_RUN/2,0,UP_RISE,shade);
 environmentBox(x+UP_HALF_WIDTH+STAIR_WALL/2,z-UP_RUN/2,STAIR_WALL/2,UP_RUN/2,0,UP_RISE,shade);
 stairSurface(x-UP_HALF_WIDTH,z-UP_RUN,x+UP_HALF_WIDTH,z-UP_RUN,0,UP_RISE,side,17);
 for(int sign=-1;sign<=1;sign+=2){
  int center=x+sign*(UP_HALF_WIDTH+640)/2;
  environmentBox(center,z-64,(640-UP_HALF_WIDTH)/2,64,0,UP_RISE,shade);
  /* Blind arch bays match the source wall silhouette without a false doorway. */
  stairSurface(center-176,z+1,center+176,z+1,0,UP_RISE-40,shade,19);
 }
}
static ROM_CODE void drawDownStaircase(int x,int z,int shade){
 drawDownStairwell(x,z,shade);
 int half=DOWN_RUN/2+32,mid=z-(DOWN_RUN+64)/2;
 /* Test each rail together with its end cap. Keep the landing, the well
  * and the other rails visible and leave the travel trigger intact. */
#if CAMERA_OCCLUSION_HIDE
 if(!cameraBoxBlocks(x-DOWN_HALF_WIDTH-STAIR_WALL,z-DOWN_RUN-STAIR_WALL,
                     x+DOWN_HALF_WIDTH+STAIR_WALL,z-DOWN_RUN,320))
#endif
  environmentBox(x,z-DOWN_RUN-STAIR_WALL/2,DOWN_HALF_WIDTH+STAIR_WALL,STAIR_WALL/2,0,320,shade);
 for(int sign=-1;sign<=1;sign+=2){
  int cx=x+sign*(DOWN_HALF_WIDTH+STAIR_WALL/2);
#if CAMERA_OCCLUSION_HIDE
  int w=STAIR_WALL/2;
  if(cameraBoxBlocks(cx-w-12,z-176,cx+w+12,z-48,336)||
     cameraBoxBlocks(cx-w,z-DOWN_RUN,cx+w,z-64,320))continue;
#endif
  environmentBox(cx,mid,STAIR_WALL/2,half-64,0,320,shade);
  environmentBox(cx,z-112,STAIR_WALL/2+16,64,0,40,shade);
  environmentBox(cx,z-112,STAIR_WALL/2+12,64,288,336,shade);
 }
}
static ROM_CODE void propStairs(int x,int z,int upward){
 int shade=environmentShade(x,z,upward?UP_RUN:DOWN_RUN);if(shade<0)return;
 if(upward)drawUpStaircase(x,z,shade);else drawDownStaircase(x,z,shade);
}
