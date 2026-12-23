/* Quick navigation, grid placement and pickup ordering follow the GBA port.
 * This solo floor keeps its state in memory and defines its own patrol quest. */
enum { FIELD, QUICK_MENU, INVENTORY, QUEST_LOG, SPELL_BOOK, SYSTEM_MENU, CHARACTER, SYSTEM_OPTIONS, SYSTEM_CONFIRM, SYSTEM_TITLE, TOWN_NPC };
enum { NO_ITEM, GOLD, HEALTH_POTION, MANA_POTION, FINE_SWORD, FINE_BOW, FINE_STAFF, PATROL_TOKEN };
enum { BAG_WIDTH=10, BAG_HEIGHT=4, BAG_CELLS=BAG_WIDTH*BAG_HEIGHT, DROP_LIMIT=16, PATROL_GOAL=8, GOLD_LIMIT=2000000000 };
static const struct { const char *name; u8 width,height,color; } itemInfo[] = {
 {"",0,0,0}, {"GOLD",0,0,23}, {"HEALING POTION",1,1,8}, {"MANA POTION",1,1,12},
 {"TEMPERED SWORD",1,3,24}, {"TEMPERED BOW",2,3,24}, {"TEMPERED STAFF",2,3,24}, {"PATROL TOKEN",2,2,23}
};
typedef struct { short x,z; u16 amount; u8 kind,age; } DungeonDrop;
static u8 belt[10];
static DungeonDrop dungeonDrops[DROP_LIMIT],townFloorDrops[DROP_LIMIT];
static unsigned purse,pickupNoticeTime,dungeonDropCount;
static int quickPage,bagX,bagY,patrolComplete;
static const char *pickupNotice;

static const char *inventoryNotice;
#include "campaign/items_adapter.inc"
static ROM_CODE void relicsPicked(const Item*it);
static ROM_CODE void resetExpedition(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignInitHeroes();campaignApplyHero();playerHealth=PLAYER_MAX_HP;magicMana=PLAYER_MAX_MANA;
#endif
 for(int i=0;i<DROP_LIMIT;i++)dungeonDrops[i]=townFloorDrops[i]=(DungeonDrop){0};
 for(int i=0;i<3;i++)equippedUpgrade[i]=0;
 for(unsigned i=0;i<10;i++)belt[i]=0;belt[0]=ITEM_HEAL;belt[1]=ITEM_MANA;
 purse=pickupNoticeTime=dungeonDropCount=0;
 quickPage=bagX=bagY=patrolComplete=0;townInitItems();townSyncEquipment();playerHealth=PLAYER_MAX_HP;magicMana=PLAYER_MAX_MANA;
}
static ROM_CODE int addToBag(int kind){
 int native=townLegacyKind(kind);if(native==ITEM_EMPTY)return kind==PATROL_TOKEN;
 portItemDepth=dungeonFloorNumber+1;return items_add(&townInventory,item_create(native,item_seed(rng^logicTicks)));
}
#if !HW_FLOOR || !CAMPAIGN_NATIVE
static ROM_CODE void recordDungeonKill(int index){
 int x=enemies[index].x,z=enemies[index].z;
 if(!CAMPAIGN_NATIVE&&kills==PATROL_GOAL){dungeonDrops[0]=(DungeonDrop){x,z,1,PATROL_TOKEN};dungeonDropCount++;}
 int kind=GOLD,amount=5+(kills%7);
 if(kills%6==0)kind=FINE_SWORD+(kills/6-1)%3;
 else if(kills%3==0)kind=(kills/3)%2?HEALTH_POTION:MANA_POTION;
 for(int i=1;i<DROP_LIMIT;i++)if(!dungeonDrops[i].kind){
  dungeonDrops[i]=(DungeonDrop){x,z,amount,kind};
  dungeonDropCount++;
  return;
 }
}
#endif
static void showPickup(const char *message){
 pickupNotice=message;
 pickupNoticeTime=2*16384;
}
static ROM_CODE int openNearbyPropFiltered(int leversOnly);
static ROM_CODE int takeNearbyDrop(void){
 int selected=-1,best=330*330;
 for(int i=0;i<DROP_LIMIT;i++){
  DungeonDrop *drop=&dungeonDrops[i];
  if(!drop->kind)continue;
  int d=distanceSq(px,pz,drop->x,drop->z);
  if(d<best&&clearShot(px,pz,drop->x,drop->z)){
   selected=i;best=d;
   if(drop->kind==PATROL_TOKEN)break;
  }
 }
 if(selected<0)return 0;
 if(!barrageRecovery&&(playerClass==1?findRangedTarget(1):meleeTarget())>=0)return 0;
 DungeonDrop *drop=&dungeonDrops[selected];
 int kind=drop->kind;
 if(kind==GOLD){
  unsigned room=GOLD_LIMIT-purse,amount=drop->amount<room?drop->amount:room;
  purse+=amount;drop->amount-=amount;
  if(!drop->amount){drop->kind=0;dungeonDropCount--;}
  showPickup(amount?"GOLD PICKED UP":"GOLD LIMIT");
  if(amount)audioPlay(AUDIO_GOLD,AUDIO_WORLD);
  return 1;
 }
 if((kind==HEALTH_POTION||kind==MANA_POTION||kind>=8)&&townBeltAdd(kind>=8?townDropItems[kind-8].kind:townLegacyKind(kind))){}
 else if(!(kind>=8?items_add(&townInventory,townDropItems[kind-8]):addToBag(kind))){
  /* A failed pickup leaves the drop intact. Never open a chest by accident. */
  if(!inTown&&openNearbyPropFiltered(1))return 1;
  showPickup("INVENTORY FULL");return 1;
 }
 if(kind>=8)relicsPicked(&townDropItems[kind-8]);
 if(kind==PATROL_TOKEN)patrolComplete=1;
 drop->kind=0;
 dungeonDropCount--;
 if(kind<8)showPickup(itemInfo[kind].name);
 else{static char name[64];item_name(&townDropItems[kind-8],name);showPickup(name);}
 audioPlay(AUDIO_ITEM,AUDIO_WORLD);
 return 1;
}
static int usePotion(int kind){
 if(playerHealth<=0)return 0;unsigned roll=item_seed(logicTicks^((unsigned)playerHealth<<16)^magicMana)|1;int maximum=kind==HEALTH_POTION?PLAYER_MAX_HP:PLAYER_MAX_MANA/64;unsigned quarter=maximum/4;if(!quarter)quarter=1;roll^=roll<<13;roll^=roll>>17;roll^=roll<<5;int amount=(quarter/2+roll%quarter)*(kind==HEALTH_POTION?(playerClass==0?4:playerClass==1?3:2):(playerClass==2?4:playerClass==1?3:2))/2;
 if(kind==HEALTH_POTION){playerHealth+=amount;if(playerHealth>PLAYER_MAX_HP)playerHealth=PLAYER_MAX_HP;}else{magicMana+=amount*64;if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;}return 1;
}
static ROM_CODE void useInventorySelection(void){inventoryNotice="";if(bagY==5){if(!townUseBelt(bagX))inventoryNotice="Belt empty";return;}int slot=townInventorySlot();if(slot>=0)townUseItem(slot);}
static ROM_CODE const HeroClip *dropClip(unsigned kind){
 if(kind<8)return &uiGroundClips[kind-1];
 const Item*it=&townDropItems[kind-8];
 if(item_is_staff(it))return &uiGroundClips[FINE_STAFF-1];
 if(item_defs[it->kind].flags&ITEM_BOW)return &uiGroundClips[FINE_BOW-1];
 if(townBeltCode(it->kind))return &uiGroundClips[(it->kind==ITEM_MANA||it->kind==ITEM_FULL_MANA?MANA_POTION:HEALTH_POTION)-1];
 return &uiGroundClips[FINE_SWORD-1];
}
static void updateDungeonDrops(void){
 if(!dungeonDropCount)return;
 for(int i=0;i<DROP_LIMIT;i++){
  DungeonDrop *drop=&dungeonDrops[i];
  if(drop->kind&&drop->age<dropClip(drop->kind)->count-1)drop->age++;
 }
}
static ROM_CODE void drawDungeonDrops(void){
 if(!dungeonDropCount)return;
 for(int i=0;i<DROP_LIMIT;i++){
  const DungeonDrop*drop=&dungeonDrops[i];
  if(!drop->kind||distanceSq(px,pz,drop->x,drop->z)>=VISIBILITY_RADIUS_SQ)continue;
  const HeroClip *clip=dropClip(drop->kind);
  const GroundArt *art=&uiGroundFrames[clip->first+drop->age];
  if(!art->w)continue;
  Point p=project(drop->x,4,drop->z);
  int scale=spriteScale(p.d);
  if(terrainVisible)setActorDepth(p.d);
  blitBounded(uiGroundPixels+art->offset,art->w,art->h,
       p.x-(art->ax*scale>>9),p.y-(art->ay*scale>>9),
       art->w*scale>>9,art->h*scale>>9,0,0,0);
 }
 actorDepth=0;
}
