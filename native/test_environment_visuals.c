#include <stdio.h>
#include <assert.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 canvas[240*160/2];
static void screenshot(const char*name){
 char path[180];snprintf(path,sizeof path,"build/%s.ppm",name);
 FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");
 for(int i=0;i<240*160;i++){
  unsigned color=palette[(canvas[i/2]>>((i&1)*8))&255];
  unsigned char rgb[]={(color&31)*255/31,((color>>5)&31)*255/31,((color>>10)&31)*255/31};
  fwrite(rgb,1,3,f);
 }fclose(f);
}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;
 fb=canvas;initFloor();reset();
 static u8 cells[6400],floors[6400];static u16 pieces[6400];
 dungeonCells=cells;dungeonFloor=floors;dungeonPieces=pieces;
 for(int i=0;i<6400;i++){cells[i]=1;pieces[i]=1;floors[i]=0;}
 px=pz=40*256+128;fx=px*256;fz=pz*256;
 for(int x=35;x<=45;x++)cells[38*80+x]=0;
 yaw=0;cutFacing=-1;updateWallCutaway();
 assert(cutRowActive&&cutRow==38&&wallCut(35,38)&&!wallCut(35,39));
 yaw=17;updateWallCutaway();assert(cutFacing==0);
 yaw=21;updateWallCutaway();assert(cutFacing==1);
 yaw=15;updateWallCutaway();assert(cutFacing==1);
 yaw=11;updateWallCutaway();assert(cutFacing==0);
 for(int i=0;i<6400;i++)cells[i]=1;
 updateWallCutaway();assert(!cutRowActive);
 puts("PASS rear wall row cutaway, boundary hysteresis, no-wall fallback");
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
 dungeonSpawnX=px+1000;dungeonSpawnZ=pz+1000;
 dungeonDownX=dungeonDownZ=70;
 worldProps[0]=(WorldProp){.x=px-140,.z=pz+240,.kind=PROP_LAMP};worldPropCount=1;
 playerClass=1;
 for(int dir=0;dir<8;dir++){
  yaw=dir*32;heading=yaw;floorCached=0;floorGridX=-1000;drawScene();
  char name[40];snprintf(name,sizeof name,"lamp-%d",dir);screenshot(name);
 }
 worldPropCount=0;yaw=0;heading=64;floorCached=0;drawScene();
 for(int dir=0;dir<8;dir++){
  heading=dir*32;floorCached=0;drawScene();
  char name[40];snprintf(name,sizeof name,"bow-%d",dir);screenshot(name);
 }
 for(int dir=0;dir<8;dir++){
  yaw=dir*32;heading=yaw;dungeonSpawnX=px-200;dungeonSpawnZ=pz+516;floorCached=0;drawScene();
  char name[40];snprintf(name,sizeof name,"stairs-%d",dir);screenshot(name);
 }
 puts("PASS eight-view lamp, bow and stair render snapshots");
}
