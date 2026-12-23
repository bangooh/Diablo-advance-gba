#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
#include "reference/floor-baseline.inc"
#include "reference/blit-baseline.inc"
static u16 referencePixels[240*160/2],actualPixels[240*160/2],background[240*160/2];
static unsigned floorCases,spriteCases;
static void floorCase(int x,int z,int angle){
 px=x;pz=z;yaw=angle;
 memset(referencePixels,0,sizeof(referencePixels));fb=referencePixels;drawFloorBaseline();
 memset(actualPixels,0,sizeof(actualPixels));fb=actualPixels;drawFloor();
 if(memcmp(referencePixels,actualPixels,sizeof(actualPixels))){fprintf(stderr,"Floor mismatch x=%d z=%d yaw=%d\n",x,z,angle);assert(0);}
 floorCases++;
}
static void spriteCase(const u8*p,int sw,int sh,const u16*bounds,int which){
 static const int scales[][2]={{1,1},{13,11},{3,5},{2,1},{5,4},{1,2},{9,7},{7,5}};
 int w=sw*scales[which][0]/scales[which][1],h=sh*scales[which][0]/scales[which][1];
 if(w<1)w=1;if(h<1)h=1;
 int left=which==4?-w/2:which==5?240-w/2:51+(which&1);
 int top=which==6?-h/2:which==7?VIEW_HEIGHT-h/2:3;
 int shade=(which*2)%16,white=which==3||which==6;
 memcpy(referencePixels,background,sizeof(background));fb=referencePixels;blitBaseline(p,sw,sh,left,top,w,h,shade,white);
 memcpy(actualPixels,background,sizeof(background));fb=actualPixels;blitBounded(p,sw,sh,left,top,w,h,shade,white,bounds);
 if(memcmp(referencePixels,actualPixels,sizeof(actualPixels))){fprintf(stderr,"Sprite mismatch case=%u variant=%d %dx%d\n",spriteCases,which,sw,sh);assert(0);}
 spriteCases++;
}
int main(void){
 setbuf(stdout,NULL);for(int i=1;i<4096;i++)recip[i]=65536/i;initFloor();reset();
 unsigned samples=0;for(int y=0;y<VIEW_HEIGHT;y++)samples+=floorRows[y].end-floorRows[y].start;assert(samples<=FLOOR_SAMPLE_CAPACITY);
 for(unsigned v=0;v<sizeof(specialFloor)/sizeof(specialFloor[0]);v++)for(int p=0;p<1024;p++)assert(specialFloor[v][15][p]==0);
 for(int angle=0;angle<256;angle++)floorCase(START_X+37,START_Z-119,angle);
 int seen[256]={0};
 for(int cell=0;cell<6400;cell++)if(dungeonCells[cell]&&!seen[dungeonFloor[cell]]){
  seen[dungeonFloor[cell]]=1;for(int angle=0;angle<256;angle+=32)floorCase((cell%80)*256+213,(cell/80)*256+17,angle);
 }
 for(int corner=0;corner<4;corner++)for(int angle=0;angle<256;angle+=16)floorCase(corner&1?20416:64,corner&2?20416:64,angle);
 fb=actualPixels;px=START_X;pz=START_Z;yaw=0;floorCached=0;restoreFloor();
 for(int i=0;i<floorFirst*120;i++)assert(actualPixels[i]==0);
 puts("PASS terrain cache leaves the unlit horizon empty");
 for(int i=0;i<8;i++){
  px+=97;pz-=31;yaw=(yaw+29)&255;restoreFloor();
  memcpy(referencePixels,actualPixels,sizeof(actualPixels));fb=actualPixels;
  drawFloorBaseline();
  assert(!memcmp(referencePixels,actualPixels,VIEW_HEIGHT*240));
 }
 printf("PASS %u floor cases: all 256 yaw values, every map material, map edges and cache reuse are pixel-identical\n",floorCases);
 for(int i=0;i<240*160/2;i++)background[i]=((i*71+19)&255)|(((i*37+11)&255)<<8);
 for(int family=0;family<3;family++){
  const Sprite*frames=family==0?player:family==1?walk:attack;
  const u16*const*rows=family==0?playerBounds:family==1?walkBounds:attackBounds;
  int count=family==0?8*PLAYER_FRAMES:family==1?8*WALK_FRAMES:8*ATTACK_FRAMES;
  for(int f=0;f<count;f++)for(int c=0;c<8;c++)spriteCase(frames[f].p,frames[f].w,frames[f].h,rows[f],c);
 }
 for(unsigned f=0;f<sizeof(monsterFrames)/sizeof(monsterFrames[0]);f++){
  const MonsterFrame*m=&monsterFrames[f];for(int c=0;c<8;c++)spriteCase(monsterPixels+m->offset,m->w,m->h,monsterRowBounds+monsterBoundsOffset[f],c);
 }
 printf("PASS %u sprite cases: all 3752 frames, scaling, clipping, parity, black pixels and flash match the original blitter\n",spriteCases);
 return 0;
}
