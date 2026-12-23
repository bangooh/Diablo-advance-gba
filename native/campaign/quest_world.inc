/* The only persistent quest state is in CampaignQuests. Regenerate floor
 * anchors in a fixed order, independently of enemies, drops and open doors. */
static u16 questSites[16];
static u8 questSiteCount;
static int questX(unsigned c){return (int)(c%80)*256+128;}
static int questZ(unsigned c){return (int)(c/80)*256+128;}
static int questBag(unsigned kind){return campaignQuestItem(kind);}
static ROM_CODE void questNotice(const char*text){magicMessage=0;showPickup(text);}
static ROM_CODE int questSeen(int i){
 const Enemy*m=&enemies[i];
 return m->health>0&&distanceSq(px,pz,m->x,m->z)<VISIBILITY_RADIUS_SQ&&clearShot(px,pz,m->x,m->z);
}
static ROM_CODE int relicsInside(int x,int z);
static ROM_CODE int lateInside(int x,int z);
static ROM_CODE int questRoomCell(int x,int z){
 if(campaignButcherOrigin&&(unsigned)(x-campaignButcherOrigin%80)<12&&(unsigned)(z-campaignButcherOrigin/80)<12)return 1;
 return questClosedCell(x,z)||relicsInside(x,z)||lateInside(x,z);
}
static ROM_CODE int questReserved(int x,int z){
 if(questRoomCell(x,z))return 1;
 for(unsigned i=0;i<questSiteCount;i++)
  if(absi(x-questSites[i]%80)<=1&&absi(z-questSites[i]/80)<=1)return 1;
 return 0;
}
/* Borrow the cathedral flood-fill queue before any wall faces are decoded.
 * A closed door can be opened, but a sealed quest room is not a legal site. */
static ROM_CODE void questFlood(void){
 for(int i=0;i<800;i++)connectedCells[i]=0;
 int c=(dungeonSpawnZ>>8)*80+(dungeonSpawnX>>8);
 if((unsigned)c>=6400)return;
 unsigned head=0,tail=1;
#if HW_FLOOR && CAMPAIGN_NATIVE
 invalidateFloorColors();
#endif
 connectQueue[0]=c;connectedCells[c>>3]=1u<<(c&7);
 while(head<tail){
  int k=connectQueue[head++];
  static const signed char d[]={-80,80,-1,1};
  for(int j=0;j<4;j++){
   int v=k+d[j];
   if((unsigned)v>=6400||(j==2&&k%80==0)||(j==3&&k%80==79))continue;
   unsigned mask=1u<<(v&7);
   if(!dungeonCells[v]||(connectedCells[v>>3]&mask))continue;
   connectedCells[v>>3]|=mask;connectQueue[tail++]=v;
  }
 }
}
static ROM_CODE unsigned questSite(unsigned salt,int radius){
 if(!questSiteCount)questFlood();
 unsigned start=item_seed(campaignSeed^salt)%6400;
 for(int r=radius;r>=0;r--)for(int n=0;n<6400;n++){
  int c=(start+n)%6400,x=c%80,z=c/80;
  if(x<3||z<3||x>76||z>76||dungeonCells[c]!=1||!(connectedCells[c>>3]&(1<<(c&7))))continue;
  if((absi(x-(dungeonSpawnX>>8))<=5&&absi(z-(dungeonSpawnZ>>8))<=5)||
     (absi(x-dungeonDownX)<=5&&absi(z-dungeonDownZ)<=5)||questReserved(x,z))continue;
  int ok=1;
  for(int j=-r;ok&&j<=r;j++)for(int i=-r;i<=r;i++)if(dungeonCells[c+j*80+i]!=1){ok=0;break;}
  if(!ok||propBlocks(questX(c),questZ(c),195))continue;
  if(questSiteCount<16)questSites[questSiteCount++]=c;
  return c;
 }
 return 0;
}
static ROM_CODE void questActor(int i,unsigned kind,unsigned cell){
 if(!cell||cell>=6400||(unsigned)i>=MONSTER_COUNT)return;
 Enemy*m=&enemies[i];
 *m=(Enemy){0};m->type=kind;m->x=m->fromX=m->toX=questX(cell);m->z=m->fromZ=m->toZ=questZ(cell);
 m->health=m->maxHealth=campaignHP(kind);m->heading=128;m->wait=20;
}
static ROM_CODE Item questRewardItem(unsigned q){
 unsigned seed=item_seed(campaignSeed^0x52574400u^q);
 if(q==6){Item it=item_create_level(ITEM_CLEAVER,seed,4);item_make_unique(&it,0);return it;}
 unsigned type=q==2?CAMPAIGN_MONSTER_GHARBAD_THE_WEAK:q==3?CAMPAIGN_MONSTER_ZHAR_THE_MAD:CAMPAIGN_MONSTER_WARLORD_OF_BLOOD;
 unsigned level=q==4?28:monsterTypes[type].level;
 unsigned base=q==4?26:monsterTypes[q==3?CAMPAIGN_MONSTER_COUNSELOR:CAMPAIGN_MONSTER_BLACK_KNIGHT].level;
 return port_quest_loot(q,seed,level+campaignDifficulty*15,base);
}
/* Apply only the affected rectangle from the generator's open layers.
 * Nothing is re-rolled and the video arena need not be borrowed mid-frame. */
static ROM_CODE void questRebuildRoom(void){
 if(!questNativeRooms())return;
 if(dungeonFloorNumber==3)questOpenBanner();
 else{
  int valor=dungeonFloorNumber==4,blind=dungeonFloorNumber==6;
  unsigned origin=valor||blind?campaignRelicOrigin:campaignWarlordOrigin;
  if(!origin)return;
  unsigned x=origin%80/2,z=origin/160,stage=campaignQuests.stage[9];
  unsigned w=valor?11:blind?13:8,h=valor?17:blind?13:7;
  for(unsigned j=0;j<h&&z+j<40;j++)for(unsigned i=0;i<w&&x+i<40;i++){
   if(valor&&stage<4&&!(j>=3&&j<=7&&((stage>=2&&i<=2)||(stage>=3&&i>=6))))continue;
   macroPlan[z+j][x+i]=((const u8*)roomPlan)[j*w+i];
  }
  campaignExpandNative(dungeonFloorNumber+1,(u8*)macroPlan,runtimeCells,runtimePieces);
 }
 floorCached=mapCacheValid=0;floorGridX=floorGridZ=-1000;
 hwMapX[0]=hwMapX[1]=hwPreparedX=-1;
}
#include "quest_early.inc"
#include "quest_talkers.inc"
#include "quest_relics.inc"
#include "quest_late.inc"

static ROM_CODE void questProps(void){
 questSiteCount=0;
 switch(dungeonFloorNumber){
 case 1:earlyProps();break;
 case 3:earlyProps();talkersProps();break;
 case 4:case 6:relicsProps();break;
 case 7:talkersProps();break;
 case 12:case 13:case 14:lateProps();break;
 }
}
static ROM_CODE void questActors(void){
 switch(dungeonFloorNumber){
 case 1:earlyActors();break;
 case 3:earlyActors();talkersActors();break;
 case 4:case 6:relicsActors();break;
 case 7:talkersActors();break;
 case 12:case 13:lateActors();break;
 }
}
static ROM_CODE void questAfterRestore(void){
 if(inTown)return;
 if(!questNativeRooms()){
  /* Only replace the newly reserved actor slots in old archived rosters.
   * Existing quest actors keep their AI, position and remaining life. */
  if((dungeonFloorNumber==1&&enemies[79].type!=CAMPAIGN_MONSTER_THE_BUTCHER)||
     (dungeonFloorNumber==3&&campaignQuests.state[7]!=3&&enemies[79].type!=CAMPAIGN_MONSTER_SNOTSPILL))earlyActors();
  if((dungeonFloorNumber==3&&enemies[78].type!=CAMPAIGN_MONSTER_GHARBAD_THE_WEAK)||
     (dungeonFloorNumber==7&&enemies[78].type!=CAMPAIGN_MONSTER_ZHAR_THE_MAD))talkersActors();
 }
 if(dungeonFloorNumber==3)earlyEnter();
 if(dungeonFloorNumber>=12&&dungeonFloorNumber<=14)lateEnter();
}
static ROM_CODE int questTalk(void){
 switch(dungeonFloorNumber){
 case 3:if(earlyTalk(79))return 1;return talkersTalk(78);
 case 7:return talkersTalk(78);
 case 13:return lateTalk(78);
 default:return 0;
 }
}
static ROM_CODE int questUse(int index){
 switch(worldProps[index].kind){
 case PROP_SIGN_CHEST:return earlyUse(index);
 case PROP_ZHAR_SHELF:return talkersUse(index);
 case PROP_BLIND_BOOK:case PROP_VALOR_BOOK:case PROP_VALOR_PEDESTAL:return relicsUse(index);
 case PROP_WARLORD_BOOK:case PROP_WAR_ARMOR:case PROP_WAR_WEAPON:return lateUse(index);
 default:return 0;
 }
}
