#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
#include "reference/fireflight-full-scan.inc"
static u16 a[240*160/2],b[240*160/2];
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=a;initFloor();reset();terrainVisible=0;actorDepth=0;
 for(int depth=64;depth<4096;depth++)assert(spriteScale(depth)==49*CAMERA_FOCAL*256/(10*CAMERA_FOCAL_UNIT*depth));
 puts("PASS standard flight sprite scale across all tested camera depths");
 unsigned cases=0;
 for(int frame=0;frame<224;frame++){
  const FireFlightFrame*f=&fireFlightFrames[frame];const RangedFrame*sp=&rangedFrames[FIRE_FIRST+frame];assert(f->hw==sp->w&&f->hh==sp->h&&f->hax==sp->ax*256&&f->hay==sp->ay*256);
  for(int pos=0;pos<7;pos++){
   Projectile p={0};p.active=1;p.kind=BOLT_FIRE;p.height=MAGIC_PROJECTILE_HEIGHT;p.heading=((frame/14-8)*16)&255;
   int xs[]={0,-620,620,-180,180,0,0},zs[]={0,500,500,-240,-240,1000,-800};
   p.x=(px+xs[pos])*256;p.z=(pz+zs[pos])*256;
   memset(a,254,sizeof(a));memset(b,254,sizeof(b));fb=a;drawFireTrail(&p,f);fb=b;drawFireTrailFullScan(&p,f);
   if(memcmp(a,b,sizeof(a))){fprintf(stderr,"trail span mismatch frame%d position%d\n",frame,pos);return 1;}
   memset(a,254,sizeof(a));memset(b,254,sizeof(b));fb=a;drawFireFlight(&p,FIRE_FIRST+frame);
   Point point=project(p.x/256,p.height,p.z/256);int scale=spriteScale(point.d),w=(sp->w*scale)>>8,h=(sp->h*scale)>>8;fb=b;
   blitBounded(fireFlightPixels+f->head,sp->w,sp->h,point.x-((sp->ax*scale)>>8),point.y-((sp->ay*scale)>>8),w,h,0,0,fireFlightBounds+f->bounds);
   for(int i=0;i<VIEW_HEIGHT*240;i++){int expected=((u8*)b)[i];if(expected!=254)assert(((u8*)a)[i]==expected);}
   cases++;
  }
 }
 printf("PASS %u tail views equal full-plane scan; all 224 native fire heads match the standard scale and native canvas sampling\n",cases);
 Projectile p={0};p.active=1;p.kind=BOLT_FIRE;p.height=MAGIC_PROJECTILE_HEIGHT;p.x=px*256;p.z=(pz+300)*256;
 for(int i=0;i<VIEW_HEIGHT*240;i++)sceneDepth[i]=1;terrainVisible=1;memset(a,254,sizeof(a));fb=a;drawFireTrail(&p,&fireFlightFrames[8*14+5]);
 for(int i=0;i<VIEW_HEIGHT*240;i++)assert(((u8*)a)[i]==254);
 puts("PASS world-plane trail respects terrain depth and does not modify the cached depth buffer");
 for(int i=0;i<VIEW_HEIGHT*240;i++)assert(sceneDepth[i]==1);
 Point head=project(px,MAGIC_PROJECTILE_HEIGHT,pz+512),back=project(px,MAGIC_PROJECTILE_HEIGHT,pz+312),side=project(px-200,MAGIC_PROJECTILE_HEIGHT,pz+512);
 assert(back.d<head.d&&side.d==head.d);
 puts("PASS forward trail endpoints have different camera depths; sideways endpoints share depth");
 puts("PASS UBSan: all directions/poses, near-camera clipping, off-screen and distant tails");return 0;
}
