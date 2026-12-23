#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"

static u16 image[240*160/2];
static void press(int input){update(0,input);update(0,0);}
static void openRoute(int key,int page){press(8);assert(quickPage==QUICK_MENU);press(key);assert(quickPage==page);}
static unsigned renderChecksum(void){
 drawSystemView();
 unsigned value=0;
 for(unsigned i=0;i<sizeof(image)/sizeof(*image);i++)value=value*33+image[i];
 return value;
}
static int mapPixel(int x,int y){return (image[y*120+x/2]>>((x&1)*8))&255;}
static unsigned dungeonHash(void){
 unsigned hash=2166136261u;
 for(int i=0;i<6400;i++)hash=(hash^dungeonCells[i]^((unsigned)dungeonPieces[i]<<8))*16777619u;
 return hash;
}
static void checkPortMap(void){
 memset(image,0,sizeof image);mapCacheValid=0;mapVisible=1;
 drawSystemMap();
 int contour=0,arrow=0;
 for(int y=0;y<160;y++)for(int x=0;x<240;x++){
  int color=mapPixel(x,y);
  if(!color)continue;
  assert(x>=MAP_BOX_X&&x<MAP_BOX_X+64&&y>=MAP_BOX_Y&&y<MAP_BOX_Y+64);
  contour+=color==23;arrow+=color==13;
 }
 assert(arrow>0&&contour>0);
 mapVisible=0;
}
static void assertMapArrow(unsigned dir){
 const u8 *arrow=map_arrows+dir*32;
 for(int y=0;y<8;y++)for(int x=0;x<8;x++){
  int set=!!(arrow[y*4+x/2]&(15<<((x&1)*4)));
  assert((mapPixel(MAP_X+x-3,MAP_Y+y-3)==13)==set);
 }
}
/* Project world coordinates without using the renderer's diamond basis. */
static void mapReferencePoint(int twiceX,int twiceZ,int *x,int *z){
 int angle=(yaw+16)&224;
 int sinYaw=sine[angle],cosYaw=sine[(angle+64)&255];
 *x=(181*(twiceX*cosYaw-twiceZ*sinYaw)+32768)>>16;
 *z=(-181*(twiceX*sinYaw+twiceZ*cosYaw)+32768)>>16;
}
static void assertMapScrolling(void){
 static u8 before[64][64];
 for(int angle=0;angle<256;angle+=32){
  yaw=angle;px=pz=40*256+128;
  int x0,y0;
  mapReferencePoint(81,81,&x0,&y0);
  memset(image,0,sizeof image);drawSystemMap();
  for(int y=0;y<64;y++)for(int x=0;x<64;x++)
   before[y][x]=mapPixel(MAP_BOX_X+x,MAP_BOX_Y+y)==23;
  for(int step=-3;step<=3;step++){
   int x1,y1;
   mapReferencePoint(81+step*2,81-step*2,&x1,&y1);
   px=(40+step)*256+128;pz=(40-step)*256+128;
   memset(image,0,sizeof image);drawSystemMap();
   int dx=x1-x0,dy=y1-y0;
   for(int y=5;y<59;y++)for(int x=5;x<59;x++){
    int bx=x+dx,by=y+dy;
    if((unsigned)bx>=64||(unsigned)by>=64)continue;
    if((absi(x-32)<=5&&absi(y-32)<=5)||(absi(bx-32)<=5&&absi(by-32)<=5))continue;
    assert((mapPixel(MAP_BOX_X+x,MAP_BOX_Y+y)==23)==before[by][bx]);
   }
  }
 }
 px=pz=40*256+128;
}
static void checkCameraMap(void){
 /* Excavate an asymmetric rectangle to distinguish rotation from mirroring. */
 reset();
 static u8 room[80*80];
 for(int z=35;z<50;z++)memset(room+z*80+34,1,13);
 const u8 *savedCells=dungeonCells;
 dungeonCells=room;
 memset(exploredMap,255,sizeof exploredMap);
 memset(enemies,0,sizeof enemies);
 px=pz=40*256+128;fx=px*256;fz=pz*256;
 mapVisible=1;
 int keptOddCorner=0;
 for(int i=0;i<4;i++){
  yaw=i*64;memset(image,0,sizeof image);drawSystemMap();
  int cx,cy;
  mapReferencePoint(81,81,&cx,&cy);
  for(int z=35;z<=50;z+=15)for(int x=34;x<=47;x+=13){
   int sx,sy;mapReferencePoint(x*2,z*2,&sx,&sy);
   assert(mapPixel(MAP_X+sx-cx,MAP_Y+sy-cy)==23);
   keptOddCorner+=(sx+sy)&1;
  }
 }
 assert(keptOddCorner);
 assertMapScrolling();
 yaw=0;memset(image,0,sizeof image);drawSystemMap();
 int cx,cy,left,top,right,bottom;
 mapReferencePoint(81,81,&cx,&cy);
 mapReferencePoint(68,100,&left,&top);
 mapReferencePoint(94,70,&right,&bottom);
 for(int y=top+1;y<bottom;y++)assert((mapPixel(MAP_X+left-cx,MAP_Y+y-cy)==23)==!((left+y)&1));
 for(int x=left+1;x<right;x++)assert((mapPixel(MAP_X+x-cx,MAP_Y+top-cy)==23)==!((x+top)&1));
 room[42*80+34]=2;mapCacheValid=0;
 memset(image,0,sizeof image);drawSystemMap();
 for(int z=42;z<=43;z++){
  int x,y;mapReferencePoint(68,2*z,&x,&y);
  assert(mapPixel(MAP_X+x-cx,MAP_Y+y-cy)!=23);
 }
 room[42*80+34]=1;mapCacheValid=0;
 memset(image,0,sizeof image);drawSystemMap();
 static u16 mapNorth[240*160/2];memcpy(mapNorth,image,sizeof image);
 yaw=15;memset(image,0,sizeof image);drawSystemMap();
 assert(!memcmp(mapNorth,image,sizeof image));
 yaw=240;memset(image,0,sizeof image);drawSystemMap();
 assert(!memcmp(mapNorth,image,sizeof image));
 yaw=16;memset(image,0,sizeof image);drawSystemMap();
 assert(memcmp(mapNorth,image,sizeof image));
 int diagX,diagY,cornerX,cornerY;
 mapReferencePoint(81,81,&diagX,&diagY);
 mapReferencePoint(68,100,&cornerX,&cornerY);
 assert(mapPixel(MAP_X+cornerX-diagX,MAP_Y+cornerY-diagY)==23);

 static const int keys[]={64,64|16,16,128|16,128,128|32,32,64|32};
 static const int testYaws[]={0,17,32,64,89,128,192,239};
 for(unsigned i=0;i<sizeof testYaws/sizeof *testYaws;i++){
  yaw=testYaws[i];
  for(dpadRotation=0;dpadRotation<3;dpadRotation++){
   for(int k=0;k<8;k++){
    px=pz=40*256+128;fx=px*256;fz=pz*256;
    update(256,keys[k]);assert(moving);
    memset(image,0,sizeof image);drawSystemMap();
    int adjust=dpadRotation==1?1:dpadRotation==2?-1:0;
    assertMapArrow((4+k+adjust)&7);
   }
  }
 }
 dpadRotation=0;
 dungeonCells=savedCells;
 reset();
 puts("PASS automap scroll stability, corner dots, door gaps, eight-step rotation and all movement arrows");
}
int main(void){
 fb=image;checkCameraMap();
 unsigned screens[7];
 press(8);screens[0]=renderChecksum();
 press(512);assert(quickPage==QUEST_LOG);screens[1]=renderChecksum();
 press(1);assert(questDetails);press(2);assert(!questDetails);press(8);
 openRoute(256,SPELL_BOOK);screens[2]=renderChecksum();
 press(16);press(128);press(1);
 assert(magicSelected==spellListSlot(spellBookId())&&quickSlots[0]==magicSelected);
 press(8);
 openRoute(64,SYSTEM_MENU);screens[3]=renderChecksum();press(8);
 openRoute(32,CHARACTER);screens[4]=renderChecksum();press(8);
 openRoute(16,INVENTORY);screens[5]=renderChecksum();
 assert(addToBag(FINE_STAFF));press(1);assert(inventoryHeld>=0);
 press(16);press(1);assert(inventoryHeld<0&&bagItems[0].cell==1&&bagGrid[1]==1&&bagGrid[2]==1);
 press(512);press(2);assert(!inventoryConfirm&&bagItems[0].kind==FINE_STAFF);
 press(512);press(1);assert(dungeonDropCount==1&&!bagItems[0].kind);
 press(8);
 openRoute(4,FIELD);assert(magicMenu&&!pickerLegacy);screens[6]=renderChecksum();
 press(256);assert(activeQuickSlot==1);
 press(32);press(1);assert(quickSlots[1]!=255);
 press(8);
 for(int i=0;i<7;i++){assert(screens[i]);for(int j=0;j<i;j++)assert(screens[i]!=screens[j]);}
 openRoute(128,FIELD);assert(mapVisible);
 updateSystemMap();assert(mapSeen(px>>8,pz>>8));
 openRoute(128,FIELD);assert(!mapVisible);
 puts("PASS all seven original shortcuts, distinct visual canvases, map toggle, quest details and quick slot assignment");
 checkPortMap();
 openRoute(64,SYSTEM_MENU);press(128);press(1);assert(quickPage==SYSTEM_OPTIONS);
 assert(OPTION_COUNT==5&&!strcmp(systemOptionNames[4],"Previous Menu"));
 press(64);assert(menuCursor==4);press(1);assert(quickPage==SYSTEM_MENU);press(8);
 puts("PASS port contour map, fixed top-right bounds, port arrow, options without map placement");

 purse=199;systemBrightness=2;
 openRoute(64,SYSTEM_MENU);press(1);assert(!strcmp(systemNotice,"Game saved"));
 purse=409;press(1);assert(!strcmp(systemNotice,"Game saved"));
 purse=600;
 press(128);press(128);press(128);press(1);assert(quickPage==SYSTEM_CONFIRM);
 press(1);assert(quickPage==FIELD&&purse==409&&activeQuickSlot==1);
 assert(systemFlash[0]==SYSTEM_SAVE_COMMIT&&systemFlash[FLASH_BANK_BYTES]==SYSTEM_SAVE_COMMIT);
 systemFlash[FLASH_BANK_BYTES+12]^=0x80;
 assert(loadCurrentGame()&&purse==199);
 purse=555;
 flashWriteBudget=12;
 assert(!saveCurrentGame()&&systemFlash[FLASH_BANK_BYTES]==255);
 flashWriteBudget=-1;
 assert(loadCurrentGame()&&purse==199);
 purse=711;assert(saveCurrentGame());assert(loadCurrentGame()&&purse==711);
 systemSnapshot.legacyMapLayout=1; /* Center placement in an older save. */
 systemSnapshot.checksum=systemSaveChecksum();
 assert(writeSystemSlot(1)&&loadCurrentGame()&&purse==711);
 checkPortMap();
 dungeonSeed=1234567;reset();
 assert(dungeonSeed&&cellOpen(px>>8,pz>>8)&&cellOpen(dungeonDownX,dungeonDownZ));
 unsigned first=dungeonHash();
 dungeonSeed=9876543;reset();
 assert(dungeonSeed&&dungeonHash()!=first);
 dungeonSeed=1234567;reset();assert(dungeonHash()==first);
 purse=333;musicVolume=0;soundVolume=10;assert(saveCurrentGame());
 dungeonSeed=0;reset();musicVolume=5;soundVolume=5;
 assert(loadCurrentGame()&&dungeonSeed==1234567&&dungeonHash()==first&&purse==333);
 assert(!musicVolume&&soundVolume==10);
 updateSystemMap();checkPortMap();
 puts("PASS different seeds, deterministic Cathedral generation and Flash reload of the same floor");
 puts("PASS Flash bank alternation, interrupted-write fallback and corrupt-slot recovery");
}
