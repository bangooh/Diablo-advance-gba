#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"

static u16 image[240*160/2],unlit[240*160/2];
static void press(int key){update(0,key);update(0,0);}
static void fixture(void){
 reset();playerClass=2;fb=image;
 px=10368;pz=6784;fx=px*256;fz=pz*256;
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
}
static void target(int x,int z){
 enemies[0]=(Enemy){.x=x,.z=z,.health=30000,.maxHealth=30000,.wait=255};
}
static void checkTargetLighting(void){
 int previous=-1;
 for(int distance=0;distance<VISIBILITY_RADIUS;distance++){
  int shade=monsterShade(distance*distance,1);
  assert(shade>=previous&&shade<=monsterShade(distance*distance,0));
  previous=shade;
 }
 assert(monsterShade(0,1)==0);
 assert(monsterShade((VISIBILITY_RADIUS/2)*(VISIBILITY_RADIUS/2),1)>0);
 assert(previous==14);
 assert(litInfraColors[0][22]!=litInfraColors[14][22]);
 assert(litStoneColors[0][22]!=litStoneColors[14][22]);
}
int main(void){
 checkTargetLighting();
 for(int i=1;i<4096;i++)recip[i]=65536/i;
 initFloor();fixture();target(px,pz+248);
 const short order[]={-1,0};
 assert(combatHighlight(order,2)==0);
 terrainVisible=0;
 memset(image,0,sizeof(image));drawMonster(0,0,0);memcpy(unlit,image,sizeof(image));
 memset(image,0,sizeof(image));drawMonster(0,0,1);assert(memcmp(unlit,image,sizeof(image)));
 int mana=magicMana;
 update(0,1);assert(attackActive&&!magicCasting);
 int impacts=0,lastHit=0;
 for(int n=0;n<150;n++){
  rng=1;update(256,1);
  if(attackHit&&!lastHit)impacts++;
  lastHit=attackHit;
 }
 assert(impacts>=2&&enemies[0].health<30000&&!magicCasts&&!projectileShots&&magicMana==mana);
 fixture();press(2);assert(magicCasting);
 fixture();
 px=50*256-41;pz=45*256+128;
 target(px+338,pz);heading=64;
 assert(!clearShot(px,pz,enemies[0].x,enemies[0].z)&&combatHighlight(order,2)<0);
 puts("PASS repeatable staff melee, B spells, brighter target and no target through closed doorway");

 fixture();
 for(int i=1;i<=PATROL_GOAL;i++){target(px,pz+180);die(0);}
 assert(kills==PATROL_GOAL&&dungeonDrops[0].kind==PATROL_TOKEN&&!patrolComplete);
 press(1);assert(patrolComplete&&!dungeonDrops[0].kind&&!attackActive);
 press(1);assert(purse>0);
 press(8);assert(quickPage==QUICK_MENU);press(512);assert(quickPage==QUEST_LOG);
 press(2);press(16);assert(quickPage==INVENTORY);
 assert(bagItems[0].kind==PATROL_TOKEN&&bagGrid[0]==bagGrid[1]);
 assert(addToBag(FINE_STAFF));bagX=2;press(256);press(1);assert(equippedUpgrade[2]);
 playerHealth=40;for(int i=0;i<4;i++)press(128);press(32);press(32);press(256);press(1);
 assert(playerHealth==70&&!belt[0]);
 assert(addToBag(FINE_SWORD));bagX=2;bagY=0;press(256);press(1);assert(!strcmp(inventoryNotice,"WRONG CLASS"));
 bagX=2;bagY=BAG_HEIGHT;press(256);press(1);assert(!equippedUpgrade[2]);
 press(2);press(4);assert(magicMenu&&quickPage==FIELD);
 press(2);assert(!magicMenu&&quickPage==QUICK_MENU);
 press(8);assert(quickPage==FIELD&&!attackActive);
 puts("PASS Quick Menu routes, grid items, weapon equip restrictions, belt potion, gold and quest completion");

 fixture();
 while(addToBag(HEALTH_POTION)){}
 dungeonDrops[1]=(DungeonDrop){px,pz,1,FINE_STAFF};dungeonDropCount++;press(1);
 assert(dungeonDrops[1].kind==FINE_STAFF&&!attackActive);
 dungeonDrops[0]=(DungeonDrop){px,pz,1,PATROL_TOKEN};dungeonDropCount++;press(1);
 assert(dungeonDrops[0].kind==PATROL_TOKEN&&!patrolComplete);
 reset();assert(!purse&&!dungeonDrops[0].kind&&!bagGrid[0]&&!patrolComplete&&belt[0]==1);
 puts("PASS inventory-full pickups are retained and reset clears the expedition");
}
