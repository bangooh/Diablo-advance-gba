#include "water_assets.h"
#include "bone_assets.h"
#include "king_assets.h"
#include "vile_assets.h"
static ROM_CODE int campaignPlaceWaterEntry(void){
 campaignWaterEntry=0;
 if(dungeonFloorNumber!=1||!campaignQuests.state[13])return 1;
 for(int y=2;y<32;y++)for(int x=2;x<32;x++){
  int clear=1;for(int j=-1;j<=6;j++)for(int i=-1;i<=6;i++)if(macroPlan[y+j][x+i]!=13)clear=0;
  if(!clear)continue;
  campaignWaterEntry=(y*2+6)*80+x*2+5;
  for(int j=0;j<6;j++)for(int i=0;i<6;i++)if(questWaterEntrance[j*6+i])macroPlan[y+j][x+i]=questWaterEntrance[j*6+i];
  return 1;
 }return 0;
}
static ROM_CODE int campaignPrepareWater(void){
 for(unsigned y=0;y<40;y++)for(unsigned x=0;x<40;x++){
  unsigned m=x<19&&y<37?questWaterMacros[y*19+x]:8;macroPlan[y][x]=m?m:7;
 }
 if(!campaignExpandNative(9,&macroPlan[0][0],runtimeCells,runtimePieces))return 0;
 dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 dungeonSpawnX=15*256+128;dungeonSpawnZ=67*256+128;dungeonDownX=dungeonDownZ=-100;
 builtDungeonSeed=dungeonSeed;builtDungeonFloor=dungeonFloorNumber;floorCached=0;floorGridX=floorGridZ=-1000;
 return runtimeCells[67*80+15]!=0;
}

static ROM_CODE void campaignPrepareBone(void){
 static const u8 rect[2][4]={{17,0,21,5},{13,0,16,5}};
 for(unsigned y=0;y<40;y++)for(unsigned x=0;x<40;x++){
  unsigned m=12;if(x<32&&y<18){const u8*map=questBoneClosed;
   for(unsigned i=0;i<2;i++)if((campaignQuests.boneGates&(1u<<i))&&x>=rect[i][0]&&y>=rect[i][1]&&x<=rect[i][2]&&y<=rect[i][3])map=questBoneOpen;
   m=map[y*32+x];if(!m)m=3;
  }macroPlan[y][x]=m;
 }
 campaignExpandNative(5,&macroPlan[0][0],runtimeCells,runtimePieces);
 dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 dungeonSpawnX=53*256+128;dungeonSpawnZ=23*256+128;dungeonDownX=dungeonDownZ=-100;
 builtDungeonSeed=dungeonSeed;builtDungeonFloor=dungeonFloorNumber;floorCached=0;floorGridX=floorGridZ=-1000;
}

static ROM_CODE int campaignPlaceKingEntry(void){
 campaignKingOrigin=0;if(dungeonFloorNumber!=2||!campaignQuests.state[12])return 1;
 for(int y=2;y<31;y++)for(int x=2;x<31;x++){
  int clear=1;for(int j=-1;j<=7;j++)for(int i=-1;i<=7;i++)if(macroPlan[y+j][x+i]!=13)clear=0;
  if(!clear)continue;campaignKingOrigin=y*160+x*2;
  for(int j=0;j<7;j++)for(int i=0;i<7;i++){int m=questKingEntryMacros[j*7+i];macroPlan[y+j][x+i]=m?m:13;}return 1;
 }return 0;
}
static ROM_CODE void campaignPrepareKing(void){
 static const u8 rect[3][4]={{20,7,23,10},{20,14,21,16},{8,1,15,11}};
 for(unsigned y=0;y<40;y++)for(unsigned x=0;x<40;x++){
  unsigned m=22;if(x<37&&y<25){const u8*map=questKingClosed;for(unsigned i=0;i<3;i++)if((campaignQuests.kingGates&(1u<<i))&&x>=rect[i][0]&&y>=rect[i][1]&&x<=rect[i][2]&&y<=rect[i][3])map=questKingOpen;m=map[y*37+x];if(!m)m=13;}
  macroPlan[y][x]=m;
  for(unsigned sub=0;sub<4;sub++){unsigned p=questL1Macros[m][sub];if(p==44||p==51)p=393;else if(p==214)p=408;else if(p==46||p==56)p=395;
   unsigned c=(y*2+(sub>>1))*80+x*2+(sub&1);runtimePieces[c]=p;runtimeCells[c]=!generatedPieceSolid[p]||p==393||p==395||p==408;}
 }
 dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 dungeonSpawnX=67*256+128;dungeonSpawnZ=29*256+128;dungeonDownX=dungeonDownZ=-100;
 builtDungeonSeed=dungeonSeed;builtDungeonFloor=dungeonFloorNumber;floorCached=0;floorGridX=floorGridZ=-1000;
}

static ROM_CODE void campaignPrepareVile(void){
 static const u8 rect[4][4]={{1,1,9,10},{11,1,20,10},{7,11,13,18},{1,18,20,24}};
 for(unsigned y=0;y<40;y++)for(unsigned x=0;x<40;x++){
  unsigned m=22;if(x<21&&y<23){const u8*map=questVileClosed;for(unsigned i=0;i<4;i++)if((campaignQuests.vileGates&(1u<<i))&&x>=rect[i][0]&&y>=rect[i][1]&&x<=rect[i][2]&&y<=rect[i][3])map=questVileOpen;m=map[y*21+x];if(!m)m=13;}
  macroPlan[y][x]=m;
  for(unsigned sub=0;sub<4;sub++){unsigned p=questL1Macros[m][sub];if(p==44||p==51)p=393;else if(p==214)p=408;else if(p==46||p==56)p=395;
   unsigned c=(y*2+(sub>>1))*80+x*2+(sub&1);runtimePieces[c]=p;runtimeCells[c]=!generatedPieceSolid[p]||p==393||p==395||p==408;}
 }
 dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 dungeonSpawnX=19*256+128;dungeonSpawnZ=20*256+128;dungeonDownX=dungeonDownZ=-100;
 builtDungeonSeed=dungeonSeed;builtDungeonFloor=dungeonFloorNumber;floorCached=0;floorGridX=floorGridZ=-1000;
}
