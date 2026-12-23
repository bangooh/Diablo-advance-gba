#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/finale.inc"
#include "campaign/loot.inc"
#endif
static void addWorldProp(int x,int z,int kind){
 if(worldPropCount<PROP_MAX)worldProps[worldPropCount++]=(WorldProp){.x=x,.z=z,.kind=kind};
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/environment_objects.inc"
#endif
static ROM_CODE void placeWorldProps(void){
 worldPropCount=0;spentProps=0;questSiteCount=0;
 if(inTown||dungeonFloorNumber==16)return;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(dungeonFloorNumber==8&&campaignQuests.state[1]){
  unsigned start=item_seed(campaignSeed^0x4d555348u)%6400;
  for(unsigned n=0;n<6400;n++){unsigned c=(start+n)%6400;int x=c%80,z=c/80,ok=x>=3&&z>=3&&x<77&&z<77;
   if(absi(x-(dungeonSpawnX>>8))<=5&&absi(z-(dungeonSpawnZ>>8))<=5||absi(x-dungeonDownX)<=5&&absi(z-dungeonDownZ)<=5)ok=0;
   for(int j=-1;j<=1&&ok;j++)for(int i=-1;i<=1;i++)if(!dungeonCells[(z+j)*80+x+i])ok=0;
   if(ok){addWorldProp(x*256+128,z*256+128,PROP_MUSHROOM_PATCH);if(campaignQuests.stage[1]>=3)spentProps|=1;break;}
  }
 }
 if(dungeonFloorNumber==19){for(unsigned i=0;i<sizeof questVileObjects/3;i++){const u8*v=questVileObjects[i];addWorldProp(v[0]*256+128,v[1]*256+128,v[2]==14?PROP_VILE_BOOK:v[2]==105?PROP_VILE_ALTAR:PROP_VILE_CIRCLE);}addWorldProp(19*256+128,16*256+128,PROP_VILE_ENTRY);return;}
 if(dungeonFloorNumber==14){
  unsigned start=item_seed(campaignSeed^0x4c415a41u)%6400;
  for(unsigned n=0;n<6400;n++){unsigned c=(start+n)%6400;int x=c%80,z=c/80,ok=x>=3&&z>=3&&x<77&&z<77;
   if(distanceSq(x*256+128,z*256+128,dungeonSpawnX,dungeonSpawnZ)<6*6*256*256||absi(x-dungeonDownX)<=5&&absi(z-dungeonDownZ)<=5)ok=0;
   for(int j=-1;j<=1&&ok;j++)for(int i=-1;i<=1;i++)if(!dungeonCells[(z+j)*80+x+i])ok=0;
   if(ok){addWorldProp(x*256+128,z*256+128,PROP_LAZ_STAND);break;}
  }
  int found=0;for(int r=2;r<=5&&!found;r++)for(int z=-r;z<=r&&!found;z++)for(int x=-r;x<=r&&!found;x++){int xx=(dungeonDownX+x)*256+128,zz=(dungeonDownZ+z)*256+128;if(canStand(xx,zz)){addWorldProp(xx,zz,PROP_VILE_ENTRY);found=1;}}
 }
 if(dungeonFloorNumber==18){for(unsigned i=0;i<sizeof questKingObjects/3;i++){const u8*v=questKingObjects[i];int kind=v[2]==1?PROP_KING_LEVER:v[2]>=2&&v[2]<=4?PROP_KING_CRUX1+v[2]-2:PROP_CHEST;addWorldProp(v[0]*256+128,v[1]*256+128,kind);}return;}
 if(dungeonFloorNumber==17){
  for(unsigned i=0;i<sizeof questBoneObjects/3;i++){const u8*v=questBoneObjects[i];int kind=v[2]==14?PROP_BONE_TOME:v[2]==51?PROP_BONE_LEVER:v[2]==19?PROP_LAMP:PROP_CHEST;addWorldProp(v[0]*256+128,v[1]*256+128,kind);}
  return;
 }
 if(dungeonFloorNumber==5){
  unsigned start=item_seed(campaignSeed^0x424f4e53u)%6400;
  for(unsigned n=0;n<6400;n++){unsigned c=(start+n)%6400;int x=c%80,z=c/80,ok=x>=3&&z>=3&&x<77&&z<77;
   int ox=x-campaignBoneOrigin%80,oz=z-campaignBoneOrigin/80;if(ox>=-2&&oz>=-2&&ox<20&&oz<18)ok=0;
   if(distanceSq(x*256+128,z*256+128,dungeonSpawnX,dungeonSpawnZ)<6*6*256*256)ok=0;
   if(absi(x-dungeonDownX)<=5&&absi(z-dungeonDownZ)<=5)ok=0;
   for(int j=-1;j<=1&&ok;j++)for(int i=-1;i<=1;i++)if(!dungeonCells[(z+j)*80+x+i])ok=0;
   if(ok){addWorldProp(x*256+128,z*256+128,PROP_BONE_BOOK);break;}
  }
 }
 if(dungeonFloorNumber==15){
  for(unsigned i=0;i<sizeof campaignFinalLevers/3;i++){
   const u8*v=campaignFinalLevers[i];unsigned o=campaignDiabloOrigins[v[0]];
   addWorldProp((2*(o%40)+v[1])*256+128,(2*(o/40)+v[2])*256+128,PROP_SWITCH);
  }
  return;
 }
#endif
 if(questNativeRooms())questProps();
 unsigned seed=dungeonSeed?dungeonSeed:424213;
 /* L1Braz is anchored on native microtile 270, on fixed and seeded maps. */
 if(dungeonSeed)for(int z=2;z<78;z++)for(int x=2;x<78;x++)if(nativeLampPiece(dungeonPieces[z*80+x]))
  addWorldProp(x*256+128,z*256+128,PROP_LAMP);
 int start=rnd(&seed)%6400,placed=0;
 for(int i=0;i<6400&&placed<12;i++){
  int at=(start+i)%6400,x=at%80,z=at/80,wx=x*256+128,wz=z*256+128;
  if(x<2||x>77||z<2||z>77||rnd(&seed)%7||environmentBlocks(wx,wz,90))continue;
  if(questNativeRooms()&&questReserved(x,z))continue;
  if(distanceSq(wx,wz,dungeonSpawnX,dungeonSpawnZ)<850*850||
     absi(x-dungeonDownX)+absi(z-dungeonDownZ)<3)continue;
  int room=1;
  for(int zz=z-1;zz<=z+1;zz++)for(int xx=x-1;xx<=x+1;xx++)if(dungeonCells[zz*80+xx]!=1)room=0;
  if(!room)continue;
  for(int j=0;j<worldPropCount;j++)
   if(distanceSq(wx,wz,worldProps[j].x,worldProps[j].z)<600*600)room=0;
  if(!room)continue;
  /* Reuse the original three slots without advancing the map RNG or
   * changing spent bits. Zero denotes large and quest chests. */
  int slot=worldPropCount;
  addWorldProp(wx,wz,placed==10?PROP_CRATE:1+placed%4);
  if(slot<worldPropCount&&(placed==0||placed==4))worldProps[slot].chestSize=1+placed/4;
  placed++;
 }
 /* Append fixed-floor lights so existing saved prop bit indices stay valid. */
 if(!dungeonSeed)for(int z=2;z<78;z++)for(int x=2;x<78;x++)if(nativeLampPiece(dungeonPieces[z*80+x]))
  addWorldProp(x*256+128,z*256+128,PROP_LAMP);
#if START_PROP_SHOWCASE
 /* Test aid: a barrel, a chest and a sarcophagus a few tiles ahead of the
  * first floor's start (appended, so saved prop bits keep their meaning). */
 if(!dungeonFloorNumber){
  static const u8 kinds[3]={PROP_BARREL,PROP_CHEST,PROP_COFFIN};
  int sx=dungeonSpawnX>>8,sz=dungeonSpawnZ>>8,placedHere=0;
  for(int ring=2;ring<=5&&placedHere<3;ring++)
   for(int dx=-ring;dx<=ring&&placedHere<3;dx++){
    int x=sx+dx,z=sz+ring,wx=x*256+128,wz=z*256+128,room=x>1&&x<78&&z>1&&z<78;
    for(int zz=z-1;room&&zz<=z+1;zz++)for(int xx=x-1;xx<=x+1;xx++)if(dungeonCells[zz*80+xx]!=1)room=0;
    if(!room||environmentBlocks(wx,wz,200))continue;
    for(int j=0;j<worldPropCount;j++)if(distanceSq(wx,wz,worldProps[j].x,worldProps[j].z)<500*500)room=0;
    if(room)addWorldProp(wx,wz,kinds[placedHere++]);
   }
 }
#endif
 /* Pre-quest saves carry bit indices for the first 28 props. */
 if(!questNativeRooms()){
  if(worldPropCount>28)worldPropCount=28;
  questProps();
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
 placeEnvironmentObjects();
#endif
}
static ROM_CODE int propBlocks(int x,int z,int radius){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown)return approvedTownBlocks(x,z,radius);
#endif
 for(int i=0;i<worldPropCount;i++){
  const WorldProp*p=&worldProps[i];
  if(p->kind==PROP_VILE_CIRCLE||p->kind==PROP_VILE_ENTRY)continue;
  if((p->kind==PROP_BARREL||p->kind==PROP_CRATE)&&(spentProps&(1u<<i)))continue;
  /* The basin rim projects beyond the contact footprint. Round the
   * corners to keep diagonal movement smooth. Even a large fountain
   * leaves the center of every neighboring tile open to a 40-unit actor. */
  if((unsigned)(p->kind-PROP_BLOOD_FOUNTAIN)<=PROP_TEAR_FOUNTAIN-PROP_BLOOD_FOUNTAIN){
   int r=radius+((p->kind==PROP_PURIFYING_FOUNTAIN||p->kind==PROP_MURKY_FOUNTAIN)?164:112);
   if(distanceSq(x,z,p->x,p->z)<r*r)return 1;
   continue;
  }
  int w=p->kind==PROP_COFFIN?COFFIN_HALF_X:p->kind==PROP_LAMP?48:43;
  int h=p->kind==PROP_COFFIN?COFFIN_HALF_Z:w;
  if(absi(x-p->x)<w+radius&&absi(z-p->z)<h+radius)return 1;
 }
 return 0;
}
static ROM_CODE void tickWorldProps(unsigned dt){
 for(int i=0;i<worldPropCount;i++){
  WorldProp*p=&worldProps[i];
  if(!p->age||p->age>=PROP_ANIMATION)continue;
  unsigned age=p->age+dt;if(age>PROP_ANIMATION)age=PROP_ANIMATION;
  if((age>>9)!=(p->age>>9)&&distanceSq(px,pz,p->x,p->z)<VISIBILITY_RADIUS_SQ)floorCached=0;
  p->age=age;
 }
}
static ROM_CODE int openNearbyProp(void){return openNearbyPropFiltered(0);}
static ROM_CODE int openNearbyPropFiltered(int leversOnly){
 int closest=-1,best=295*295;
 for(int i=0;i<worldPropCount;i++){
  const WorldProp*p=&worldProps[i];
  if(leversOnly&&p->kind!=PROP_SWITCH&&p->kind!=PROP_BONE_LEVER&&p->kind!=PROP_KING_LEVER)continue;
  if(p->kind==PROP_LAMP||p->kind==PROP_VILE_CIRCLE||p->kind==PROP_VILE_ALTAR||p->kind==PROP_VILE_ENTRY||(spentProps&(1u<<i)))continue;
  int d=distanceSq(px,pz,p->x,p->z);
  if(d<best&&clearShot(px,pz,p->x,p->z)){closest=i;best=d;}
 }
 if(closest<0)return 0;
 WorldProp*p=&worldProps[closest];
 #if HW_FLOOR && CAMPAIGN_NATIVE
 if(p->kind>=PROP_BLOOD_FOUNTAIN)return useEnvironmentObject(closest);
 if(p->kind>=PROP_SIGN_CHEST&&questUse(closest)){floorCached=0;return 1;}
 if(p->kind==PROP_MUSHROOM_PATCH){
  if(campaignQuests.state[1]!=2||campaignQuests.stage[1]!=2){showPickup("A PATCH OF MUSHROOMS");return 1;}
  if(campaignMushroomDrop(ITEM_BLACK_MUSHROOM,p->x,p->z)){campaignQuests.stage[1]=3;spentProps|=1u<<closest;audioPlay(AUDIO_ITEM,AUDIO_WORLD);}else showPickup("NO DROP SPACE");return 1;
 }
 if(p->kind==PROP_LAZ_STAND){
  if(campaignQuests.stage[15])return 1;Item staff=item_create(ITEM_STAFF_OF_LAZARUS,item_seed(campaignSeed^0x4c415a53u));if(campaignQuestDrop(&staff,p->x,p->z)){campaignQuests.stage[15]=1;spentProps|=1u<<closest;}else showPickup("NO DROP SPACE");return 1;
 }
 if(p->kind==PROP_VILE_BOOK){unsigned left=(p->x>>8)<20;campaignQuests.vileGates|=left?1:2;spentProps|=1u<<closest;campaignPrepareVile();campaignFloorTiles();px=(left?11:27)*256+128;pz=13*256+128;fx=px*256;fz=pz*256;return 1;}
 if(p->kind==PROP_KING_LEVER||(p->kind>=PROP_KING_CRUX1&&p->kind<=PROP_KING_CRUX3)){
  spentProps|=1u<<closest;p->age=PROP_ANIMATION;
  if(p->kind==PROP_KING_LEVER)campaignQuests.kingGates|=(p->z>>8)==18?1:2;
  else {int intact=0;for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind>=PROP_KING_CRUX1&&worldProps[i].kind<=PROP_KING_CRUX3&&!(spentProps&(1u<<i)))intact++;if(!intact)campaignQuests.kingGates|=4;}
  campaignPrepareKing();campaignFloorTiles();audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;
 }
 if(p->kind==PROP_BONE_BOOK){
  campaignQuests.state[14]=2;campaignQuests.stage[14]=1;spentProps|=1u<<closest;
  int up[2],down[2];prepareCampaignTerrain(6,dungeonSeed,up,down);campaignFloorTiles();
  showPickup("THE CHAMBER OF BONE");audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;
 }
 if(p->kind==PROP_BONE_LEVER){campaignQuests.boneGates|=(p->z>>8)<20?1:2;spentProps|=1u<<closest;p->age=PROP_ANIMATION;campaignPrepareBone();campaignFloorTiles();audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;}
 if(p->kind==PROP_BONE_TOME){if(townBookLevels[SPELL_GUARDIAN]<15)townBookLevels[SPELL_GUARDIAN]++;campaignQuests.state[14]=3;campaignQuests.stage[14]=2;spentProps|=1u<<closest;p->age=PROP_ANIMATION;showPickup("GUARDIAN SPELL LEARNED");audioPlay(AUDIO_ITEM,AUDIO_WORLD);return 1;}
 if(p->kind==PROP_SWITCH){
  spentProps|=1u<<closest;p->age=PROP_ANIMATION;campaignApplySeals();
  floorRecords[15].spent=spentProps;
  showPickup((spentProps&15)==15?"DIABLO'S SEAL OPEN":"SEAL RELEASED");
  audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;
 }
 if(!lootContainer(closest)){showPickup("NO DROP SPACE");return 1;}
#else
 int slot=1;
 while(slot<DROP_LIMIT&&dungeonDrops[slot].kind)slot++;
 if(slot==DROP_LIMIT){showPickup("NO DROP SPACE");return 1;}
 int kind=(p->kind==PROP_BARREL||p->kind==PROP_CRATE)?GOLD:p->kind==PROP_COFFIN?MANA_POTION:HEALTH_POTION;
 dungeonDrops[slot]=(DungeonDrop){p->x,p->z,kind==GOLD?10+randomN(10):1,kind};
 dungeonDropCount++;
#endif
 spentProps|=1u<<closest;p->age=1;floorCached=0;
 showPickup(p->kind==PROP_CRATE?"CRATE BROKEN":p->kind==PROP_BARREL?"BARREL BROKEN":p->kind==PROP_COFFIN?"SARCOPHAGUS OPEN":"CHEST OPEN");
 audioPlay((p->kind==PROP_BARREL||p->kind==PROP_CRATE)?AUDIO_PROP_BREAK:p->kind==PROP_COFFIN?AUDIO_PROP_COFFIN:AUDIO_PROP_OPEN,AUDIO_WORLD);
 return 1;
}
static ROM_CODE void rememberFloor(void){
 if(inTown){for(unsigned i=0;i<DROP_LIMIT;i++)townFloorDrops[i]=dungeonDrops[i];return;}
 FloorRecord*r=&floorRecords[dungeonFloorNumber];
 r->visited=1;r->spent=spentProps;r->trapSpent=trapSpent;r->doorCount=0;
 for(int cell=0;cell<6400&&r->doorCount<24;cell++)if(dungeonCells[cell]==2&&doorOpen(cell))
  r->doors[r->doorCount++]=cell;
 for(int i=0;i<200;i++)r->explored[i]=0;
 for(int z=0;z<80;z+=2)for(int x=0;x<80;x+=2)if(mapSeen(x,z)){
  int n=(z/2)*40+x/2;r->explored[n>>3]|=1<<(n&7);
 }
 for(int i=0;i<10;i++)r->dead[i]=0;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health<=0)r->dead[i>>3]|=1<<(i&7);
 for(int i=0;i<DROP_LIMIT;i++)r->drops[i]=dungeonDrops[i];
}
static ROM_CODE void revisitFloor(void){
 if(inTown){for(unsigned i=0;i<DROP_LIMIT;i++){dungeonDrops[i]=townFloorDrops[i];dungeonDropCount+=dungeonDrops[i].kind!=0;}return;}
 const FloorRecord*r=&floorRecords[dungeonFloorNumber];
 if(!r->visited)return;
 spentProps=r->spent;trapSpent=r->trapSpent;
 for(unsigned i=0;i<r->doorCount&&i<24;i++){
  unsigned cell=r->doors[i];if(cell<6400&&dungeonCells[cell]==2)openDoors[cell>>3]|=1<<(cell&7);
 }
 for(int n=0;n<1600;n++)if(r->explored[n>>3]&(1<<(n&7))){
  int cell=(n/40)*160+(n%40)*2,mask=3<<(cell&7);
  exploredMap[cell>>3]|=mask;exploredMap[(cell>>3)+10]|=mask;
 }
 for(int i=0;i<MONSTER_COUNT;i++)if(r->dead[i>>3]&(1<<(i&7))){enemies[i].health=0;enemies[i].corpse=0;enemies[i].x=enemies[i].z=0;}
 for(int i=0;i<DROP_LIMIT;i++){dungeonDrops[i]=r->drops[i];dungeonDropCount+=dungeonDrops[i].kind!=0;}
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignRestoreFinale();
#endif
}
static ROM_CODE int useStairs(void){
 int downX=dungeonDownX*256+128,downZ=dungeonDownZ*256+128;
 int portalTrip=magicPortal&&distanceSq(px,pz,magicPortalX,magicPortalZ)<180*180;
 if(!inTown&&dungeonFloorNumber==1&&campaignWaterEntry&&distanceSq(px,pz,(campaignWaterEntry%80)*256+128,(campaignWaterEntry/80)*256+128)<360*360){campaignQuests.returnX=px;campaignQuests.returnZ=pz;campaignRegionRequest=17;}
 if(!inTown&&dungeonFloorNumber==5&&campaignQuests.stage[14]&&distanceSq(px,pz,(campaignBoneOrigin%80+6)*256+128,(campaignBoneOrigin/80+7)*256+128)<360*360){campaignQuests.returnX=px;campaignQuests.returnZ=pz;campaignRegionRequest=18;}
 if(!inTown&&dungeonFloorNumber==2&&campaignKingOrigin&&distanceSq(px,pz,(campaignKingOrigin%80+12)*256+128,(campaignKingOrigin/80+7)*256+128)<360*360){campaignQuests.returnX=px;campaignQuests.returnZ=pz;campaignRegionRequest=19;}
 if(!inTown&&dungeonFloorNumber==14&&campaignQuests.stage[15]>=2){for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind==PROP_VILE_ENTRY&&distanceSq(px,pz,worldProps[i].x,worldProps[i].z)<180*180){campaignQuests.returnX=px;campaignQuests.returnZ=pz;campaignRegionRequest=20;}}
 if(portalTrip)campaignRegionRequest=inTown?campaignQuests.portalFloor:255;
 int up=distanceSq(px,pz,dungeonFloorNumber==16?14*256+128:dungeonFloorNumber==17?54*256+128:dungeonFloorNumber==18?66*256+128:dungeonSpawnX,dungeonFloorNumber==18?26*256+128:dungeonSpawnZ)<180*180&&!inTown&&(TOWN_ENABLED||dungeonFloorNumber>0);
 if(dungeonFloorNumber==19)up=campaignQuests.state[15]==3&&distanceSq(px,pz,19*256+128,16*256+128)<180*180;
 if(!campaignRegionRequest&&!up&&(dungeonFloorNumber>=15||distanceSq(px,pz,downX,downZ)>=185*185))return 0;
 if(dungeonFloorNumber==19)up=campaignQuests.state[15]==3&&distanceSq(px,pz,19*256+128,16*256+128)<180*180;
 if(!up&&!campaignRegionRequest&&dungeonFloorNumber==19)return 0;
 int next=campaignRegionRequest==255?-1:campaignRegionRequest?campaignRegionRequest-1:inTown?0:dungeonFloorNumber==16?1:dungeonFloorNumber==17?5:dungeonFloorNumber==18?2:dungeonFloorNumber==19?14:dungeonFloorNumber+(up?-1:1);campaignRegionRequest=0;
 int wasTown=inTown;
 if(!up&&!portalTrip&&!inTown){
  if(dungeonFloorNumber==3&&campaignBannerOrigin&&campaignQuests.stage[7]<3){questNotice("RETURN THE TAVERN SIGN");return 1;}
  if(dungeonFloorNumber==12&&campaignWarlordOrigin&&!campaignQuests.stage[11]){questNotice("READ THE WARLORD BOOK");return 1;}
 }
 if(!portalTrip&&!inTown&&dungeonFloorNumber==14&&next==15&&campaignQuests.state[15]!=3){showPickup("LAZARUS MUST BE DEFEATED");return 1;}
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(next>=CAMPAIGN_FLOORS)
#else
 if(next>=CATHEDRAL_FLOORS)
#endif
 {showPickup("END OF THE CATHEDRAL");return 1;}
 if(!dungeonFloorNumber)campaignSeed=dungeonSeed;
 rememberFloor();
 campaignLoadingBegin();campaignLoadingStep(20,"Saving current level");
 if(!saveCurrentGame()){campaignLoadingEnd();showPickup("SAVE FAILED - STAYING HERE");return 1;}
 unsigned previousSeed=dungeonSeed;int previousFloor=dungeonFloorNumber;
 inTown=next<0;dungeonFloorNumber=inTown?0:next;
 dungeonSeed=next>0?(campaignSeed^((unsigned)next*0x9e3779b9u))|1:campaignSeed;
 campaignLoadingSelectArt();campaignLoadingStep(30,"Preparing destination");
 if(!selectDungeon()){
  inTown=wasTown;dungeonFloorNumber=previousFloor;dungeonSeed=previousSeed;selectDungeon();
  campaignLoadingEnd();showPickup("FLOOR LOAD FAILED");return 1;
 }
 campaignLoadingStep(55,inTown?"Preparing town":"Placing monsters");
 px=dungeonSpawnX;pz=dungeonSpawnZ;placeWorldProps();
 for(int i=0;i<800;i++)openDoors[i]=exploredMap[i]=0;
 for(int i=0;i<DROP_LIMIT;i++)dungeonDrops[i]=(DungeonDrop){0};
 dungeonDropCount=trapSpent=0;
 // The hero and backpack carry over; rooms are regenerated from their seed.
 int health=playerHealth,killsSoFar=kills;
 initMonsters();playerHealth=health;kills=killsSoFar;
 resetProjectiles();
 int mana=magicMana,selected=magicSelected,level=magicLevel;
 magicReset();magicMana=mana;magicSelected=selected;magicLevel=level;
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignApplyHero();
#endif
 placeDungeonTraps();revisitFloor();restoreArchivedFloor();campaignQuestEnter();
 px=up?dungeonDownX*256+128:dungeonSpawnX;pz=up?dungeonDownZ*256+128:dungeonSpawnZ;
 if((previousFloor==16&&next==1)||(previousFloor==17&&next==5)||(previousFloor==18&&next==2)||(previousFloor==19&&next==14)){px=campaignQuests.returnX;pz=campaignQuests.returnZ;}
 if(portalTrip){if(inTown){px=50*256+128;pz=46*256+128;}else{px=campaignQuests.portalX;pz=campaignQuests.portalZ;campaignQuests.portalFloor=0;}}
 campaignRestorePortal();
 if(next==18&&campaignQuests.state[12]<2){campaignQuests.state[12]=2;campaignQuests.stage[12]=1;}
 if(next==16&&campaignQuests.state[13]<2){campaignQuests.state[13]=2;campaignQuests.stage[13]=1;campaignWaterQuestState=2;}
 if(inTown!=wasTown)yaw=heading=inTown?224:0;
 fx=px*256;fz=pz*256;meleeLock=meleeSwingTarget=-1;chaseWaypointActive=0;
 lastMapCell=-1;mapCacheValid=0;floorCached=0;floorGridX=floorGridZ=-1000;
 static const char*labels[]={"CATHEDRAL 1","CATHEDRAL 2","CATHEDRAL 3","CATHEDRAL 4","CATACOMBS 5","CATACOMBS 6","CATACOMBS 7","CATACOMBS 8","CAVES 9","CAVES 10","CAVES 11","CAVES 12","HELL 13","HELL 14","HELL 15","HELL 16"};
 campaignLoadingStep(85,"Preparing monster frames");
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignWarmMonsters();
#endif
 campaignLoadingEnd();
 showPickup(inTown?"TRISTRAM":next==16?"POISONED WATER SUPPLY":next==17?"CHAMBER OF BONE":next==18?"SKELETON KING LAIR":next==19?"UNHOLY ALTAR":labels[next]);audioPlay(AUDIO_STAIRS,AUDIO_WORLD);
 return 1;
}

/* Procedural surfaces use the same near clipping and depth as masonry. */
static ROM_CODE void propSurface(int x0,int z0,int x1,int z1,int low,int high,int shade,int material){
 WallVertex p[4]={wallVertex(x0,low,z0,0,80),wallVertex(x1,low,z1,32,80),
                  wallVertex(x1,high,z1,32,0),wallVertex(x0,high,z0,0,0)};
 wallPolygon(p,masonryTextures[material][shade],1);
}
static ROM_CODE void propTop(int x0,int z0,int x1,int z1,int h,int shade,int material){
 WallVertex p[4]={wallVertex(x0,h,z0,0,80),wallVertex(x1,h,z0,32,80),
                  wallVertex(x1,h,z1,32,0),wallVertex(x0,h,z1,0,0)};
 wallPolygon(p,masonryTextures[material][shade],1);
}
static ROM_CODE void propBox(int x,int z,int w,int length,int low,int high,int shade,int material){
 int x0=x-w,x1=x+w,z0=z-length,z1=z+length;
 propTop(x0,z0,x1,z1,high,shade,material);
 propSurface(x0,z0,x0,z1,low,high,shade,material);
 propSurface(x1,z1,x1,z0,low,high,shade,material);
 propSurface(x1,z0,x0,z0,low,high,shade,material);
 propSurface(x0,z1,x1,z1,low,high,shade,material);
}
/* Lamps and barrels lit at or beyond PROP_LOD_SHADE draw their eight-sided
 * rings with every other corner: four sides, half the polygons. 0 (default)
 * makes every one four-sided; 16 restores eight sides everywhere. */
#ifndef PROP_LOD_SHADE
#define PROP_LOD_SHADE 0
#endif
static ROM_CODE void propBarrel(int x,int z,int height,int shade){
 static const signed char corners[8][2]={{-18,-38},{18,-38},{38,-18},{38,18},{18,38},{-18,38},{-38,18},{-38,-18}};
 const int stride=shade>=PROP_LOD_SHADE?2:1;
 for(int i=0;i<8;i+=stride){
  int n=(i+stride)&7;
  int ax=x+corners[i][0],az=z+corners[i][1],bx=x+corners[n][0],bz=z+corners[n][1];
  if((bx-ax)*(pz-az)-(bz-az)*(px-ax)<0)
   propSurface(ax,az,bx,bz,0,height,shade,4);
  WallVertex top[4]={wallVertex(x,height,z,16,40),wallVertex(ax,height,az,0,0),
   wallVertex(bx,height,bz,32,0),wallVertex(x,height,z,16,40)};
  wallPolygon(top,masonryTextures[4][shade],1);
 }
}
static ROM_CODE void lampRound(int x,int z,int lowerRadius,int upperRadius,int bottom,int top,int shade,int material){
 static const signed char ring[8][2]={{-71,-71},{0,-100},{71,-71},{100,0},{71,71},{0,100},{-71,71},{-100,0}};
 /* Odd corners: a square rotated 45 degrees to the camera's default view. */
 const int stride=shade>=PROP_LOD_SHADE?2:1;
 for(int i=stride-1;i<8;i+=stride){
  int next=(i+stride)&7;
  int ax=x+ring[i][0]*upperRadius/100,az=z+ring[i][1]*upperRadius/100;
  int bx=x+ring[next][0]*upperRadius/100,bz=z+ring[next][1]*upperRadius/100;
  WallVertex face[4]={wallVertex(x+ring[i][0]*lowerRadius/100,bottom,z+ring[i][1]*lowerRadius/100,0,80),
   wallVertex(x+ring[next][0]*lowerRadius/100,bottom,z+ring[next][1]*lowerRadius/100,32,80),
   wallVertex(bx,top,bz,32,0),wallVertex(ax,top,az,0,0)};
  wallPolygon(face,masonryTextures[material][shade],1);
  WallVertex lid[4]={wallVertex(x,top,z,16,40),wallVertex(ax,top,az,0,0),
   wallVertex(bx,top,bz,32,0),wallVertex(x,top,z,16,40)};
  wallPolygon(lid,masonryTextures[material][shade],1);
 }
}
#include "stairs_geometry.inc"
#if PROP_SPRITES
#include "sarc_textures.h"
/* The original sarcophagus as a 3D box: its top and only the sides turned
 * towards the camera, textured from Objects\Sarc.CEL. */
static ROM_CODE void boxFace(int x0,int z0,int x1,int z1,int low,int high,const u8*tex,int rows){
 WallVertex q[4]={wallVertex(x0,low,z0,0,rows),wallVertex(x1,low,z1,32,rows),
                  wallVertex(x1,high,z1,32,0),wallVertex(x0,high,z0,0,0)};
 wallPolygon(q,tex,1);
}
static ROM_CODE void propSarcophagus(int x,int z,int shade,int open){
 const int x0=x-SARC_HALF_X,x1=x+SARC_HALF_X,z0=z-SARC_HALF_Z,z1=z+SARC_HALF_Z,h=SARC_HEIGHT;
 /* Faces are tested against the camera, which sits behind the hero. */
 const int back=CAMERA_UPRIGHT_WALLS?CAMERA_EYE_BACK:CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z/CAMERA_PITCH_UNIT;
 const int cx=px-(back*sine[yaw]>>8),cz=pz-(back*sine[(yaw+64)&255]>>8);
 const u8*side=sarcTextures[SARC_LONG][shade],*end=sarcTextures[SARC_SHORT][shade];
 if(cx>x1)boxFace(x1,z0,x1,z1,0,h,side,80);
 if(cx<x0)boxFace(x0,z1,x0,z0,0,h,side,80);
 if(cz<z0)boxFace(x1,z0,x0,z0,0,h,end,80);
 if(cz>z1)boxFace(x0,z1,x1,z1,0,h,end,80);
 WallVertex top[4]={wallVertex(x1,h,z0,0,0),wallVertex(x0,h,z0,32,0),
                    wallVertex(x0,h,z1,32,80),wallVertex(x1,h,z1,0,80)};
 wallPolygon(top,sarcTextures[open?SARC_TOP_OPEN:SARC_TOP][shade],1);
}
#include "chest_textures.h"
/* The original small chest as a 3D box, the same way, from Chest1.CEL; an
 * open chest stands its lid on the hinge edge. */
static ROM_CODE void propChest(int x,int z,int shade,int open){
 const int x0=x-CHEST_HALF_X,x1=x+CHEST_HALF_X,z0=z-CHEST_HALF_Z,z1=z+CHEST_HALF_Z,h=CHEST_HEIGHT;
 const int back=CAMERA_UPRIGHT_WALLS?CAMERA_EYE_BACK:CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z/CAMERA_PITCH_UNIT;
 const int cx=px-(back*sine[yaw]>>8),cz=pz-(back*sine[(yaw+64)&255]>>8);
 const u8*side=chestTextures[CHEST_ZSIDE][shade],*end=chestTextures[CHEST_XSIDE][shade];
 if(cx>x1)boxFace(x1,z0,x1,z1,0,h,side,32);
 if(cx<x0)boxFace(x0,z1,x0,z0,0,h,side,32);
 if(cz<z0)boxFace(x1,z0,x0,z0,0,h,end,32);
 if(cz>z1)boxFace(x0,z1,x1,z1,0,h,end,32);
 WallVertex top[4]={wallVertex(x1,h,z0,0,0),wallVertex(x0,h,z0,32,0),
                    wallVertex(x0,h,z1,32,32),wallVertex(x1,h,z1,0,32)};
 wallPolygon(top,chestTextures[open?CHEST_TOP_OPEN:CHEST_TOP][shade],1);
 if(open){
  const u8*lid=chestTextures[CHEST_LID][shade];
  if(cz<z1)boxFace(x1,z1,x0,z1,h,h+CHEST_LID_HEIGHT,lid,32);else boxFace(x0,z1,x1,z1,h,h+CHEST_LID_HEIGHT,lid,32);
 }
}
#endif
#if PROP_SPRITES
#include "prop_sprites.h"
/* One scaled row; shadow pixels (254) color the floor but keep its depth. */
static __attribute__((noinline)) int propSpriteRow(volatile u16*fbRow,u16*depth,const u8*row,
 const u8*lut,int x,int stop,int sx,int stepx,int z){
 int hit=0;
 for(;x<stop;x++,sx+=stepx){
  int a=row[sx>>16];
  if(a==255||z>=depth[x])continue;
  int color=lut[a==254?PROP_SPRITE_SHADOW_COLOR:a];
  volatile u16*o=fbRow+(x>>1);
  if(x&1)*o=(*o&255)|(color<<8);else *o=(*o&0xff00)|color;
  if(a!=254){depth[x]=z;hit=1;}
 }
 return hit;
}
/* Barrels are drawn from the original object art (re-projected offline) into the terrain cache after the floor: color plus
 * a per-row billboard depth, like an actor that stays. */
/* Camera position: CAMERA_ACTIVE_DEPTH back along the view axis, i.e. this
 * far behind the hero on the ground and this high (less an object's middle). */
#define PROP_CAMERA_BACK (CAMERA_UPRIGHT_WALLS?CAMERA_EYE_BACK:CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z/CAMERA_PITCH_UNIT)
#define PROP_CAMERA_RISE ((CAMERA_UPRIGHT_WALLS?CAMERA_EYE_HEIGHT:CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y/CAMERA_PITCH_UNIT)-80)
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/approved_props.inc"
#include "campaign/quest_prop_render.inc"
#include "campaign/fountain_props.h"
#include "campaign/small_chests.h"
#endif
#if CAMERA_OCCLUSION_HIDE
/* Only physical props in front of the hero; interaction data stays intact. */
static ROM_CODE int cameraHideProp(const WorldProp*p,int index){
 if(inTown||distanceSq(px,pz,p->x,p->z)>=VISIBILITY_RADIUS_SQ)return 0;
 if(p->kind==PROP_BARREL||(p->kind>=PROP_BONE_BOOK&&p->kind<=PROP_MUSHROOM_PATCH))return 0; /* 2D art uses its actual opaque pixels. */
 int spent=(spentProps>>index)&1;
 if(spent&&(p->kind==PROP_BARREL||p->kind==PROP_CRATE))return 0;
 int h=160,r=56,halfZ=0;
 if(p->kind==PROP_LAMP){h=LAMP_BOWL_HEIGHT+90;r=56;}
 else if(p->kind==PROP_COFFIN){h=56;r=86;}
 else if(p->kind==PROP_CHEST||p->kind==PROP_SIGN_CHEST)h=spent?104:59;
 else if(p->kind==PROP_VALOR_PEDESTAL){h=102;r=58;halfZ=49;}
 else if(p->kind==PROP_WAR_ARMOR||p->kind==PROP_ARMOR_STAND){h=spent?147:151;r=52;halfZ=30;}
 else if(p->kind==PROP_WAR_WEAPON||p->kind==PROP_WEAPON_RACK){h=spent?147:167;r=51;halfZ=30;}
 else if(p->kind==PROP_ZHAR_SHELF){h=167;r=63;halfZ=31;}
 else if(p->kind==PROP_BOOKSTAND||(p->kind>=PROP_BLIND_BOOK&&p->kind<=PROP_WARLORD_BOOK)){h=spent?125:136;halfZ=40;}
 else if(p->kind==PROP_CRATE)h=92;
 else if(p->kind==PROP_SWITCH)h=105;
 if(!halfZ)halfZ=r;
 if(!cameraBoxBlocks(p->x-r,p->z-halfZ,p->x+r,p->z+halfZ,h))return 0;
 if(!cameraHideCell(p->x>>8,p->z>>8))cameraHiddenObjects++;
 cameraHideMark(p->x>>8,p->z>>8);return 1;
}
#endif
static ROM_CODE void drawPropSprites(void){
 static u16 limits[256];
 const int camX=px-(PROP_CAMERA_BACK*sine[yaw]>>8),camZ=pz-(PROP_CAMERA_BACK*sine[(yaw+64)&255]>>8);
 for(int i=0;i<worldPropCount;i++){
  const WorldProp*p=&worldProps[i];
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(p->kind==PROP_CHEST||p->kind==PROP_SIGN_CHEST){
   /* Both orientations are anchored to the same floor position. Test
    * silhouette occlusion in drawPropImage, including the large quest chest. */
   unsigned side=((p->x>>8)^(p->z>>8)^campaignSeed)&1;
   unsigned frame=!(spentProps&(1u<<i))?0:p->age&&p->age<PROP_ANIMATION/2?1:2;
   unsigned size=p->chestSize?p->chestSize:3;
   const QuestPropFrame*f=&smallChestFrames[(size-1)*6+side*3+frame];
   drawPropImage(p,f,smallChestPixels+f->offset,0);
   continue;
  }
#endif
#if CAMERA_OCCLUSION_HIDE
  if(p->kind==PROP_CRATE&&cameraHideProp(p,i))continue;
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(p->kind==PROP_BONE_LEVER||p->kind==PROP_KING_LEVER||(p->kind>=PROP_KING_CRUX1&&p->kind<=PROP_KING_CRUX3)){drawQuestObject(p,p->kind>=PROP_KING_CRUX1?2+p->kind-PROP_KING_CRUX1:1,(spentProps>>i)&1);continue;}
  if(p->kind==PROP_VILE_ENTRY)continue;
  if(p->kind>=PROP_BLOOD_FOUNTAIN&&p->kind<=PROP_TEAR_FOUNTAIN){
   const QuestPropFrame*f=&fountainFrames[p->kind-PROP_BLOOD_FOUNTAIN];
   drawPropImage(p,f,fountainPixels+f->offset,((spentProps>>i)&1)?5:0);
   continue;
  }
  if(p->kind==PROP_MUSHROOM_PATCH){drawQuestObject(p,8,(spentProps>>i)&1);continue;}
  if(p->kind==PROP_VILE_CIRCLE){drawQuestGround(p,5,(spentProps>>i)&1);continue;}
  if(p->kind==PROP_VILE_ALTAR||p->kind==PROP_LAZ_STAND){drawQuestObject(p,p->kind==PROP_VILE_ALTAR?6:7,(spentProps>>i)&1);continue;}
  if(p->kind==PROP_BONE_BOOK||p->kind==PROP_BONE_TOME||p->kind==PROP_VILE_BOOK){drawQuestObject(p,0,(spentProps>>i)&1);continue;}
#endif
  if(p->kind!=PROP_BARREL&&p->kind!=PROP_CRATE)continue;
  int dx=p->x-px,dz=p->z-pz,d=dx*dx+dz*dz;
  if(d>=VISIBILITY_RADIUS_SQ||dx*sine[yaw]+dz*sine[(yaw+64)&255]<-96*256||!clearShot(px,pz,p->x,p->z))continue;
  Point foot=project(p->x,0,p->z);
  if(foot.d<WALL_NEAR)continue;
  int shade=divi(root(d)*15,VISIBILITY_RADIUS),spent=(spentProps>>i)&1,index;
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(!spent&&p->kind==PROP_CRATE){drawApprovedProp(7,p->x,p->z,shade,0);continue;}
#endif
  /* The camera is close: the view angle of an object follows the ray from
   * the camera, not the camera pitch. Pick the nearest rendered angle. */
  int elevation=0;
  if(!spent&&p->kind!=PROP_BARREL){
   int hx=p->x-camX,hz=p->z-camZ,reach=root(hx*hx+hz*hz);
   while(elevation<PROP_SPRITE_ELEVATIONS-1&&
         PROP_CAMERA_RISE*1000>propSpriteElevationEdges[elevation]*reach)elevation++;
  }
  int step=(p->age*8)>>12;
  index=!spent?(p->kind==PROP_BARREL?PROP_SPRITE_BARREL_2D:PROP_SPRITE_BARREL+elevation):PROP_SPRITE_BREAK+(p->age?(step>7?7:step):7);
  const PropSprite*f=&propSprites[index];
  /* Size from the depth at mid-height; verticals lean as the pitched
   * camera's do: shear (1/256 pixel per row) = side*pitchY / ground rise. */
  const int middle=90;
  int nativeBarrel=p->kind==PROP_BARREL&&!spent;
  int depth=nativeBarrel?foot.d:foot.d-middle*CAMERA_PITCH_Y/CAMERA_PITCH_UNIT;
  int scale=spriteScale(depth);if(f->res!=16)scale=divi(scale*16,f->res);
  int sn=sine[yaw],cs=sine[(yaw+64)&255];
  int side=(dx*cs-dz*sn)>>8,ahead=(dx*sn+dz*cs)>>8;
  int lean=nativeBarrel?0:divi(side*CAMERA_PITCH_Y*256,CAMERA_PITCH_Z*foot.d+CAMERA_PITCH_Y*ahead*CAMERA_PITCH_Y/CAMERA_PITCH_UNIT);
  int w=(f->w*scale)>>8,h=(f->h*scale)>>8;
  int left=foot.x-((f->ax*scale)>>8),top=foot.y-((f->ay*scale)>>8);
  int reachX=(absi(lean)*h>>8)+1;
  if(w<1||h<1||left-reachX>=240||left+w+reachX<=0||top>=VIEW_HEIGHT||top+h<=0)continue;
  int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
  int stepx=divi(f->w*65536,w),stepy=divi(f->h*65536,h);
#if CAMERA_OCCLUSION_HIDE
  /* Restored 2D barrel: use the displayed pixels, not the old 3D box height. */
  if(nativeBarrel&&!inTown&&foot.d<CAMERA_ACTIVE_DEPTH-36){
   static const signed char probes[7][2]={{0,-8},{0,-30},{0,-52},{-9,-20},{9,-20},{-9,-42},{9,-42}};
   const u8*img=propSpritePixels+f->offset;int hidden=0;
   for(int j=0;j<7;j++){
    int xx=CAMERA_CENTER_X+probes[j][0]-left,yy=GROUND_Y+probes[j][1]-top;
    if((unsigned)xx<(unsigned)w&&(unsigned)yy<(unsigned)h&&img[(yy*stepy>>16)*f->w+(xx*stepx>>16)]!=255){hidden=1;break;}
   }
   if(hidden){if(!cameraHideCell(p->x>>8,p->z>>8))cameraHiddenObjects++;cameraHideMark(p->x>>8,p->z>>8);continue;}
  }
#endif
  /* limits[c]: first destination column sampling source column c or later. */
  for(int c=0,dst=0,sample=0;c<=f->w;c++){
   while(sample<(c<<16)){sample+=stepx;dst++;}
   limits[c]=dst;
  }
  const u8*pixels=propSpritePixels+f->offset,*bounds=propSpriteBounds+2*f->bounds,*lut=shades[shade];
  setActorDepth(foot.d);
  for(int yy=ys,sy=ys*stepy;yy<ye;yy++,sy+=stepy){
   int r=sy>>16,b0=bounds[2*r],b1=bounds[2*r+1];
   int begin=limits[b0],end=limits[b1];
   int y=top+yy,rowLeft=left+((lean*(foot.y-y))>>8);
   if(rowLeft+begin<0)begin=-rowLeft;if(rowLeft+end>240)end=240-rowLeft;
   if(begin>=end)continue;
   if(propSpriteRow(fb+y*120,sceneDepth+y*240,pixels+r*f->w,lut,rowLeft+begin,rowLeft+end,
      begin*stepx,stepx,actorRowDepth(y))){wallRowCovered[y]=1;terrainVisible=1;}
  }
 }
 actorDepth=0;
}
#endif
/* Zero means the lamp was rejected when the current terrain was built.
 * Keep the projected bowl center with that terrain so animation cannot outlive
 * a hidden lamp or pick up the mask of another prop in the same cell. */
static u8 lampBowlRow[PROP_MAX];
static ROM_CODE int lampBowlCenter(int forward){
 /* Seat the sprite on the coals, not the far edge of the bowl. The
  * depth test keeps the near lip in front of the flame. */
 int d=cameraDepth(forward,LAMP_BOWL_HEIGHT+1);
 int rise=cameraRise(forward,LAMP_BOWL_HEIGHT+1);
 int y=GROUND_Y-divi(rise*CAMERA_FOCAL+d*(CAMERA_FOCAL_UNIT/2),d*CAMERA_FOCAL_UNIT);
 return y>0?y:0;
}
static ROM_CODE void drawWorldProps(void){
 if(inTown)return;
 int sn=sine[yaw],cs=sine[(yaw+64)&255];
 for(int i=0;i<worldPropCount;i++){
  const WorldProp*p=&worldProps[i];
  lampBowlRow[i]=0;
#if HW_FLOOR && CAMPAIGN_NATIVE && PROP_SPRITES
  if((p->kind>=PROP_BLIND_BOOK&&p->kind<=PROP_ZHAR_SHELF)||p->kind>=PROP_BOOKSTAND){
   int dx=p->x-px,dz=p->z-pz,d=dx*dx+dz*dz;
   if(d>=VISIBILITY_RADIUS_SQ)continue;
   /* Circumscribed radius <80, tallest rack 167. Reject a whole model
    * before tracing sight or submitting any of its component surfaces. */
   int far=((dx*sn+dz*cs)>>8)+80,depth=cameraDepthUnclamped(far,0);
   if(depth<WALL_NEAR||(absi((dx*cs-dz*sn)>>8)-80)*CAMERA_FOCAL>CAMERA_CENTER_X*CAMERA_FOCAL_UNIT*depth||
      cameraRise(far,167)*CAMERA_FOCAL<(GROUND_Y-VIEW_HEIGHT)*CAMERA_FOCAL_UNIT*depth||
      !clearShot(px,pz,p->x,p->z))continue;
#if CAMERA_OCCLUSION_HIDE
   if(cameraHideProp(p,i))continue;
#endif
   /* Keep small inlays and book spines out of the near wall 2x2 pass. */
   int savedDetail=wallKeepDetail;wallKeepDetail=1;
   drawQuestFurniture(p,(spentProps>>i)&1,divi(root(d)*15,VISIBILITY_RADIUS));
   wallKeepDetail=savedDetail;
   continue;
  }
#endif
#if CAMERA_OCCLUSION_HIDE
  if((p->kind==PROP_LAMP||p->kind==PROP_COFFIN||p->kind==PROP_SWITCH)&&cameraHideProp(p,i))continue;
#endif
  int dx=p->x-px,dz=p->z-pz,d=dx*dx+dz*dz;
  if(d>=VISIBILITY_RADIUS_SQ||dx*sn+dz*cs<-96*256||!clearShot(px,pz,p->x,p->z))continue;
  int shade=divi(root(d)*15,VISIBILITY_RADIUS),frame=p->age>>10;
  if((spentProps&(1u<<i))&&!frame)frame=1;
if(p->kind==PROP_VILE_ENTRY){if(dungeonFloorNumber==14?campaignQuests.stage[15]>=2:campaignQuests.state[15]==3)magicArt(ART_RPORTAL2,magicTicks%16,0,p->x,0,p->z,shade);continue;}
if(p->kind==PROP_SWITCH){
   propBox(p->x,p->z,42,36,0,42,shade,16);
   propBox(p->x,p->z+(frame?18:-18),7,7,42,105,shade,15);continue;
  }
#if PROP_SPRITES
  if(p->kind==PROP_COFFIN){propSarcophagus(p->x,p->z,shade,frame!=0);continue;}
  if(p->kind==PROP_CHEST){
#if !(HW_FLOOR && CAMPAIGN_NATIVE)
   propChest(p->x,p->z,shade,frame!=0);
#endif
   continue;}
  if(p->kind!=PROP_LAMP)continue;
#endif
  if(p->kind==PROP_CHEST){
   propBox(p->x,p->z,43,33,0,46,shade,4);
   if(!frame)propBox(p->x,p->z,46,35,46,62,shade,4);
   else{
    propTop(p->x-33,p->z-23,p->x+33,p->z+23,47,shade<10?shade+4:14,4);
    propBox(p->x,p->z+29,46,8,46,62+frame*9,shade,4);
   }
  }else if(p->kind==PROP_COFFIN){
   propBox(p->x,p->z,55,85,0,43,shade,0);
   if(frame)propTop(p->x-43,p->z-69,p->x+43,p->z+69,44,shade<10?shade+4:14,0);
   propBox(p->x+frame*14,p->z+frame*6,57,86,43,56,shade,0);
  }else if((p->kind==PROP_BARREL||p->kind==PROP_CRATE)){
#if !PROP_SPRITES
   if(frame<4)propBarrel(p->x,p->z,82-frame*22,shade);
   else propBox(p->x,p->z,46,36,0,8,shade,4);
#endif
  }else{
   /* L1.MIN 270: broad stone foot, slender iron post and open fire bowl. */
   if(p->kind==PROP_LAMP)lampBowlRow[i]=lampBowlCenter((dx*sn+dz*cs)>>8);
   lampRound(p->x,p->z,50,34,0,16,shade,16);
   lampRound(p->x,p->z,16,7,16,38,shade,15);
   propBox(p->x,p->z,5,5,38,242,shade,15);
   lampRound(p->x,p->z,10,52,238,268,shade,15);
   lampRound(p->x,p->z,56,56,268,LAMP_BOWL_HEIGHT,shade,15);
   lampRound(p->x,p->z,44,44,LAMP_BOWL_HEIGHT,LAMP_BOWL_HEIGHT+1,shade,19);
  }
 }
 if(dungeonFloorNumber<15)propStairs(downStairX(),downStairZ(),0);
 propStairs(upStairX(),upStairZ(),1);
}
/* Floor illumination removed for performance. The animated flame below
 * retains shade 0 (no distance attenuation) and normal terrain occlusion. */
#include "lamp_flames.h"
static ROM_CODE void drawLampFlames(void){
 for(int i=0;i<worldPropCount;i++){
  const WorldProp*p=&worldProps[i];
  if(!lampBowlRow[i]||p->kind!=PROP_LAMP)continue;
  Point foot=project(p->x,0,p->z);
#if CAMERA_UPRIGHT_WALLS
  int center=foot.x;
#else
  int center=project(p->x,LAMP_BOWL_HEIGHT,p->z).x;
#endif
  int frame=(logicTicks+i*7)%LAMP_FLAME_FRAMES;
  int scale=divi(465*CAMERA_FOCAL*256,foot.d*99*CAMERA_FOCAL_UNIT);
  int w=(LAMP_FLAME_WIDTH*scale)>>8,h=(LAMP_FLAME_HEIGHT*scale)>>8;
  int left=center-((LAMP_FLAME_ANCHOR_X*scale)>>8),top=lampBowlRow[i]-h;
  setActorDepth(foot.d);
  blitBounded(lampFlamePixels+frame*LAMP_FLAME_WIDTH*LAMP_FLAME_HEIGHT,
       LAMP_FLAME_WIDTH,LAMP_FLAME_HEIGHT,left,top,w,h,0,0,0);
 }
 actorDepth=0;
}
