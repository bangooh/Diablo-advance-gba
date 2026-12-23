#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"

static u16 screen[240*160/2];
static void quietEnemies(void){for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};}
static void place(int x,int z,int angle){px=x;pz=z;fx=x*256;fz=z*256;yaw=heading=angle;floorCached=0;}
static void tap(int keys){update(0,keys);update(0,0);}

static void wallChecks(void){
 const int z=256,x=256;
 static u8 texture[2560];
 for(int i=0;i<2560;i++)texture[i]=(i/32==56)?23:43;
 place(0,0,32);fb=screen;clearTerrainDepth();
 WallVertex quad[4]={wallVertex(x-128,0,z,0,80),wallVertex(x+128,0,z,32,80),
  wallVertex(x+128,WALL_HEIGHT,z,32,0),wallVertex(x-128,WALL_HEIGHT,z,0,0)};
 wallPolygon(quad,texture,1);
 int rowStart=-1,firstX=-1,lastX=0,firstY=0,lastY=0,n=0;
 for(int px=0;px<240;px++){
  int sum=0,count=0;
  for(int y=0;y<VIEW_HEIGHT;y++)if(((screen[y*120+px/2]>>((px&1)*8))&255)==23){sum+=y;count++;}
  if(!count)continue;
  int center=(sum+count/2)/count;
  if(firstX<0){firstX=px;firstY=center;}lastX=px;lastY=center;n++;
  if(px==116)rowStart=center;
 }
 assert(n>22&&lastX>firstX&&rowStart>=0);
 int center=firstY+(lastY-firstY)*(116-firstX)/(lastX-firstX);
 assert(absi(rowStart-center)<=2);
 reset();quietEnemies();place(10304,5440,176);
 memset(screen,0,sizeof screen);clearTerrainDepth();drawWalls(sine[yaw],sine[(yaw+64)&255]);
 int walls=0;for(int i=0;i<VIEW_HEIGHT*240;i++)walls+=sceneDepth[i]!=65535;
 assert(walls>0);
 /* A nearby side wall extends behind the hero but remains in view.
  * Its submitted face must match direct camera-space clipping. */
 static u16 expected[240*160/2];
 for(int angle=0;angle<256;angle+=8){
  place(0,0,angle);fb=screen;
  memset(screen,0,sizeof screen);clearTerrainDepth();
  texturedFace(-256,-256,-256,256,masonryTextures[0],sine[yaw],sine[(yaw+64)&255],1,WALL_HEIGHT);
  memcpy(expected,screen,sizeof screen);
  memset(screen,0,sizeof screen);clearTerrainDepth();
  WallVertex side[4]={wallVertex(-256,0,-256,0,80),wallVertex(-256,0,256,32,80),
   wallVertex(-256,WALL_HEIGHT,256,32,0),wallVertex(-256,WALL_HEIGHT,-256,0,0)};
  int shade=divi(256*15,VISIBILITY_RADIUS);
  wallPolygon(side,masonryTextures[0][shade],1);
  assert(!memcmp(expected,screen,sizeof screen));
 }
 puts("PASS side wall continuity across 32 camera angles");
 puts("PASS continuous perspective mortar and clipped near-wall coverage");
}
static void worldChecks(void){
 reset();quietEnemies();
 const int door=3650,x=(door%80)*256-128,z=(door/80)*256+128;
 place(x,z,64);
 enemies[0]=(Enemy){.x=x+576,.z=z,.health=400,.maxHealth=400};
 assert(!clearShot(px,pz,enemies[0].x,enemies[0].z));drawScene();assert(!renderedMonsters);
 assert(tryDoorToggle(door));drawScene();assert(renderedMonsters&&playerCanTarget(0,576*576));
 reset();quietEnemies();
 worldProps[0]=(WorldProp){.x=px,.z=pz+150,.kind=PROP_CHEST};
 worldProps[1]=(WorldProp){.x=px+175,.z=pz,.kind=PROP_BARREL};
 worldProps[2]=(WorldProp){.x=px-175,.z=pz,.kind=PROP_COFFIN};
 worldPropCount=3;
 assert(propBlocks(px,pz+150,40));
 assert(openNearbyProp()&&(spentProps&1));tickWorldProps(4096);
 assert(worldProps[0].age==4096);unsigned drops=dungeonDropCount;
 assert(openNearbyProp()&&(spentProps&2)&&dungeonDropCount==drops+1&&!propBlocks(px+175,pz,40));
 assert(openNearbyProp()&&(spentProps&4));
 purse=17;playerHealth=55;dungeonSeed=0;campaignSeed=0;dungeonFloorNumber=0;
 place(dungeonDownX*256+128,dungeonDownZ*256+128,0);
 assert(useStairs()&&dungeonFloorNumber==1&&dungeonSeed&&purse==17&&playerHealth==55);
 assert(saveCurrentGame());purse=0;dungeonFloorNumber=0;
 assert(loadCurrentGame()&&dungeonFloorNumber==1&&purse==17);
 place(dungeonSpawnX,dungeonSpawnZ,0);
 assert(useStairs()&&dungeonFloorNumber==0&&spentProps==7&&dungeonDropCount==3);
 puts("PASS closed-door actor hiding, chest/coffin/barrel actions, stairs, floor return and save");
}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;
 initFloor();fb=screen;reset();
 wallChecks();worldChecks();
 enterSystemPage(SYSTEM_TITLE);drawSystemView();
 assert(quickPage==SYSTEM_TITLE);
 tap(1);assert(titlePage==TITLE_HERO&&titleSaved);
 tap(128);tap(1);assert(titlePage==TITLE_CLASS);
 tap(128);tap(1);assert(titlePage==TITLE_DIFFICULTY);
 tap(128);tap(1);assert(quickPage==FIELD&&playerClass==1&&campaignDifficulty==1&&dungeonFloorNumber==0);
 puts("PASS boot menu, saved/new hero routing, class and difficulty");
}
