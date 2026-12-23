/* The Butcher and Ogden's Sign. The 16-quest save already stores bannerTold,
 * both outcomes of the sign exchange and the Cleaver's pending-delivery bit.
 * Only the current floor's deterministic actor cell lives outside that save. */
#include "quest_early_assets.h"
enum { EARLY_SLOT=79, EARLY_CLEAVER_DUE=129 };
static u16 earlyHome;

static ROM_CODE void earlyProps(void){
 earlyHome=0;
 if(inTown)return;
 if(dungeonFloorNumber==1&&campaignQuests.state[6]){
  /* RND6's piece 367 is (3,3). Populate one cell beyond it on both axes. */
  earlyHome=campaignButcherOrigin?campaignButcherOrigin+4*80+4:questSite(0x42555443u,2);
 }else if(dungeonFloorNumber==3&&campaignQuests.state[7]){
  earlyHome=campaignBannerOrigin?campaignBannerOrigin+12*80+8:questSite(0x534e4f54u,1);
  unsigned chest=campaignBannerOrigin?campaignBannerOrigin+3*80+10:questSite(0x5349474eu,1);
  if(chest)addWorldProp(questX(chest),questZ(chest),PROP_SIGN_CHEST);
 }
}
static ROM_CODE void earlyActors(void){
 if(!earlyHome||inTown)return;
 if(dungeonFloorNumber==1&&campaignQuests.state[6]&&campaignQuests.state[6]!=3)
  questActor(EARLY_SLOT,CAMPAIGN_MONSTER_THE_BUTCHER,earlyHome);
 if(dungeonFloorNumber==3&&campaignQuests.state[7]){
  if(campaignBannerOrigin){
   for(unsigned j=0;j<sizeof banner_guards/sizeof banner_guards[0];j++){
    const u8*v=banner_guards[j];questActor(j,v[2],campaignBannerOrigin+v[1]*80+v[0]);
   }
  }
  questActor(EARLY_SLOT,CAMPAIGN_MONSTER_SNOTSPILL,earlyHome);
 }
}
static ROM_CODE int earlyProtected(int i){
 return i==EARLY_SLOT&&!inTown&&dungeonFloorNumber==3&&campaignQuests.state[7]&&
        campaignQuests.stage[7]<3&&enemies[i].type==CAMPAIGN_MONSTER_SNOTSPILL;
}
static ROM_CODE void earlyEnter(void){
 /* Ogden can finish the quest in town while the archived actor is neutral.
  * Do not replace the archived actor or guards when the gates open. */
 if(inTown||dungeonFloorNumber!=3||campaignQuests.stage[7]<3)return;
 for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind==PROP_SIGN_CHEST){
  spentProps|=1u<<i;worldProps[i].age=PROP_ANIMATION;
 }
}
static ROM_CODE int earlyTalk(int i){
 if(!earlyProtected(i)||playerHealth<=0)return 0;
 Enemy*m=&enemies[i];
 if(m->health<=0||distanceSq(px,pz,m->x,m->z)>=380*380||!questSeen(i))return 0;
 CampaignQuests*q=&campaignQuests;
 if(q->stage[7]<2){
  q->state[7]=2;q->stage[7]=2;
  if(campaignBannerOrigin)questRebuildRoom();
  questNotice("BRING ME THE TAVERN SIGN");
 }else{
  int slot=questBag(ITEM_TAVERN_SIGN);
  if(slot<0){questNotice("FIND THE TAVERN SIGN");return 1;}
  townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};
  q->state[7]=3;q->stage[7]=4;
  if(campaignBannerOrigin)questRebuildRoom();
  m->wait=0;questNotice("SNOTSPILL ATTACKS");
 }
 return 1;
}
static ROM_CODE int earlyUse(int index){
 WorldProp*p=&worldProps[index];
 if(p->kind!=PROP_SIGN_CHEST)return 0;
 if(inTown||playerHealth<=0||dungeonFloorNumber!=3||(spentProps&(1u<<index)))return 1;
 if(campaignQuests.stage[7]!=2){questNotice("CHEST LOCKED");return 1;}
 Item sign=item_create(ITEM_TAVERN_SIGN,item_seed(campaignSeed^0x5349474eu));
 /* Open from the player's reachable side of this solid prop. */
 if(!campaignQuestDrop(&sign,px,pz)){questNotice("NO DROP SPACE");return 1;}
 spentProps|=1u<<index;p->age=1;floorCached=0;
 audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);questNotice("TAVERN SIGN");return 1;
}
static ROM_CODE int earlyTown(unsigned npc){
 CampaignQuests*q=&campaignQuests;
 if(!inTown||playerHealth<=0)return -1;
 if(npc==2&&(q->state[6]==1||q->state[6]==2)){
  q->state[6]=2;return TOWN_TEXT_BUTCH9;
 }
 if(npc!=1||!(q->visited&4)||!q->state[7]||q->state[7]==3)return -1;
 if(!q->bannerTold){
  q->bannerTold=1;
  if(q->state[7]==1){q->state[7]=2;q->stage[7]=1;}
  return town_dialogue_notice[11];
 }
 int slot=questBag(ITEM_TAVERN_SIGN);
 if(slot<0||q->stage[7]!=2)return -1;
 Item crest=item_create(ITEM_HARLEQUIN_CREST,item_seed(campaignSeed^0x47524953u));
 if(!item_make_unique(&crest,5)||!campaignQuestDrop(&crest,px,pz)){
  questNotice("NO DROP SPACE");return town_dialogue_notice[11];
 }
 townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};
 q->state[7]=3;q->stage[7]=3;audioPlay(AUDIO_ITEM,AUDIO_WORLD);return town_dialogue_notice[12];
}
static ROM_CODE int earlyDeliver(void){
 Enemy*m=&enemies[EARLY_SLOT];Item it=questRewardItem(6);
 if(!((m->type==CAMPAIGN_MONSTER_THE_BUTCHER&&!m->health&&campaignQuestDrop(&it,m->x,m->z))||
       campaignQuestDrop(&it,px,pz)))return 0;
 campaignQuests.stage[6]=2;audioPlay(AUDIO_ITEM,AUDIO_WORLD);questNotice("THE BUTCHER'S CLEAVER");return 1;
}
static ROM_CODE void earlyKilled(int i){
 if(i!=EARLY_SLOT||inTown||dungeonFloorNumber!=1||enemies[i].type!=CAMPAIGN_MONSTER_THE_BUTCHER||
    !campaignQuests.state[6]||campaignQuests.state[6]==3)return;
 campaignQuests.state[6]=3;campaignQuests.stage[6]=EARLY_CLEAVER_DUE;
 if(!earlyDeliver())questNotice("MAKE ROOM FOR THE CLEAVER");
}
static ROM_CODE void earlyStep(void){
 if(inTown||dungeonFloorNumber!=1||!campaignQuests.state[6]||playerHealth<=0)return;
 if(campaignQuests.stage[6]==EARLY_CLEAVER_DUE){
  if(!(logicTicks&7))earlyDeliver();
 }else if(!campaignQuests.stage[6]&&enemies[EARLY_SLOT].type==CAMPAIGN_MONSTER_THE_BUTCHER&&
          enemies[EARLY_SLOT].health>0&&questSeen(EARLY_SLOT)){
  campaignQuests.stage[6]=1;questNotice("AHH, FRESH MEAT!");
 }
}
