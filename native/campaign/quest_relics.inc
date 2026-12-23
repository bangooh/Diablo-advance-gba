/* Halls of the Blind (7) and Valor (5). Native offsets and quest stages
 * follow reference/gameplay/src/quests.c, including completion on pickup. */
#include "quest_relic_assets.h"
static ROM_CODE void relicsActors(void){
 if(inTown||!questNativeRooms()||!campaignRelicOrigin)return;
 if(dungeonFloorNumber==4&&campaignQuests.state[9]){
  for(unsigned i=0;i<sizeof relic_valor_guards/sizeof relic_valor_guards[0];i++){
   const u8*v=relic_valor_guards[i];
   questActor(i,CAMPAIGN_MONSTER_HORNED_DEMON,campaignRelicOrigin+v[1]*80+v[0]);
  }
 }else if(dungeonFloorNumber==6&&campaignQuests.state[8]){
  for(unsigned i=0;i<sizeof relic_blind_guards/sizeof relic_blind_guards[0];i++){
   const u8*v=relic_blind_guards[i];
   questActor(i,CAMPAIGN_MONSTER_ILLUSION_WEAVER,campaignRelicOrigin+v[1]*80+v[0]);
  }
 }
}
static ROM_CODE int relicsInside(int x,int z){
 if(inTown||!questNativeRooms()||!campaignRelicOrigin)return 0;
 int dx=x-campaignRelicOrigin%80,dz=z-campaignRelicOrigin/80;
 if(dx< -2||dz< -2)return 0;
 if(dungeonFloorNumber==6&&campaignQuests.state[8])return dx<=27&&dz<=27;
 return dungeonFloorNumber==4&&campaignQuests.state[9]&&dx<=23&&dz<=35;
}
static ROM_CODE void relicsProps(void){
 unsigned origin=questNativeRooms()?campaignRelicOrigin:0;
 if(dungeonFloorNumber==6&&campaignQuests.state[8]){
  unsigned book=questSite(0x424c494eu,2);
  if(book)addWorldProp(questX(book),questZ(book),PROP_BLIND_BOOK);
 }else if(dungeonFloorNumber==4&&campaignQuests.state[9]){
  unsigned book=origin?origin+24*80+9:questSite(0x56414c42u,1);
  if(book)addWorldProp(questX(book),questZ(book),PROP_VALOR_BOOK);
  unsigned base=origin?origin+16*80+9:questSite(0x56414c50u,1);
  if(base)addWorldProp(questX(base),questZ(base),PROP_VALOR_PEDESTAL);
 }
}
/* The stones sit inside sealed rooms until their wall opens. Ordinary
 * canStand placement would move them outside the gate or refuse the drop.
 * Older campaigns keep their original terrain and get accessible drops. */
static ROM_CODE int relicsDrop(const Item*it,unsigned offset){
 if(!questNativeRooms()||!campaignRelicOrigin)return campaignQuestDrop(it,px,pz);
 unsigned cell=campaignRelicOrigin+offset;
 if(cell>=6400)return 0;
 int x=questX(cell),z=questZ(cell),slot=-1;
 for(int i=1;i<DROP_LIMIT;i++){
  if(!dungeonDrops[i].kind){if(slot<0)slot=i;}
  else if(distanceSq(x,z,dungeonDrops[i].x,dungeonDrops[i].z)<128*128)return 0;
 }
 if(slot<0)return 0;
 int record=townFreeDropRecord();if(record<0)return 0;
 townDropItems[record]=*it;
 dungeonDrops[slot]=(DungeonDrop){x,z,1,8+record};dungeonDropCount++;
 return 1;
}
static ROM_CODE int relicsStones(void){
 static const u16 offsets[]={10*80+3,10*80+15,17*80+9};
 unsigned occupied=0;
 for(unsigned i=1;i<DROP_LIMIT;i++)if(dungeonDrops[i].kind)occupied|=1u<<i;
 for(unsigned n=0;n<3;n++){
  Item stone=item_create(ITEM_BLOOD_STONE,item_seed(campaignSeed^0x424c4f44u^n));
  if(relicsDrop(&stone,offsets[n]))continue;
  /* Release only records allocated by this attempt. The item pool uses
   * references from live drops, so clearing each drop releases its slot. */
  for(unsigned i=1;i<DROP_LIMIT;i++)if(!(occupied&(1u<<i))&&dungeonDrops[i].kind){
   dungeonDrops[i]=(DungeonDrop){0};dungeonDropCount--;
  }
  return 0;
 }
 return 1;
}
static ROM_CODE int relicsUse(int index){
 unsigned kind=worldProps[index].kind,blind=kind==PROP_BLIND_BOOK;
 if(!blind&&kind!=PROP_VALOR_BOOK&&kind!=PROP_VALOR_PEDESTAL)return 0;
 unsigned q=blind?8:9,stage=campaignQuests.stage[q];
 if(inTown||playerHealth<=0||dungeonFloorNumber!=(blind?6:4)||!campaignQuests.state[q]||campaignQuests.state[q]==3)return 1;
 if(kind==PROP_VALOR_BOOK){
  if(stage)return 1;
  if(!relicsStones())goto full;
  questNotice("FIND THREE BLOOD STONES");
 }else{
  int slot=-1;
  if(blind){if(stage)return 1;}
  else{
   if(!stage){questNotice("READ THE BOOK FIRST");return 1;}
   if(stage>=4)return 1;
   slot=questBag(ITEM_BLOOD_STONE);
   if(slot<0){questNotice("NEED A BLOOD STONE");return 1;}
  }
  if(blind||stage==3){
   Item it=item_create(blind?ITEM_OPTIC_AMULET_0:ITEM_ARKAINES_VALOR,item_seed(campaignSeed^(blind?0x4f505449u:0x56414c52u)));
   if(!item_make_unique(&it,blind?3:7)||!relicsDrop(&it,blind?5*80+5:3*80+9))goto full;
  }
  if(slot>=0)townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};
 }
 campaignQuests.state[q]=2;campaignQuests.stage[q]=stage+1;
 if(kind!=PROP_VALOR_PEDESTAL||stage==3)spentProps|=1u<<index;
 if(kind!=PROP_VALOR_BOOK){
  if(questNativeRooms()&&campaignRelicOrigin)questRebuildRoom();
  questNotice(blind?"HALLS OF THE BLIND":stage==3?"ARKAINE'S VALOR":stage==1?"ONE STONE PLACED":"TWO STONES PLACED");
 }
 audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;
full:
 questNotice("NO DROP SPACE");return 1;
}
static ROM_CODE void relicsPicked(const Item*it){
 unsigned q=it->kind==ITEM_OPTIC_AMULET_0?8:it->kind==ITEM_ARKAINES_VALOR?9:16;
 if(q<16&&campaignQuests.state[q]==2&&campaignQuests.stage[q]==(q==8?1:4))campaignQuests.state[q]=3;
}
