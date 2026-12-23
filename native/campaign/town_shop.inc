/* Port NPC option order and original vendor rules; bitmap UI adapter. */
#include "port_items/generated/town_dialogue.h"
#include "port_items/generated/dialogue_text.inc"
static int townNpc,townMenuMode,townChoice,townAction,townSlot,townResult,townSpeechRow;
static unsigned townQuotePrice,townQuoteHash,townSpeechId;
static const char *const townOptionLabels[]={"Buy basic items","Buy premium items","Buy items","Buy items","View item / 50 gold","Sell items","Repair items","Recharge staves","Identify an item","Say goodbye","Talk"};
static ROM_CODE unsigned townOption(unsigned row){
 static const u8 smith[]={10,0,1,5,6,9},witch[]={10,2,5,7,9},healer[]={10,3,9},cain[]={10,8,9},boy[]={10,4,9},other[]={10,9};
 return townNpc==0?smith[row]:townNpc==3?witch[row]:townNpc==6?healer[row]:townNpc==7?cain[row]:townNpc==5?boy[row]:other[row];
}
static unsigned townOptionCount(void){return townNpc==0?6:townNpc==3?5:townNpc==6||townNpc==7||townNpc==5?3:2;}
static unsigned townService(void){return townAction==5?(townNpc==3?SHOP_WITCH_SELL:SHOP_SMITH_SELL):townAction==6?SHOP_REPAIR:townAction==7?SHOP_RECHARGE:SHOP_IDENTIFY;}
static ROM_CODE int townQuote(unsigned slot,Item *it,unsigned *price){
 if(townAction==VENDOR_BOY&&!townWirtPaid)return SHOP_NO_GOLD;
 if(townAction<VENDOR_COUNT){if(townAction==VENDOR_PREMIUM)return premium_quote(&townStocks[1],&townPremium,slot,it,price);return vendor_quote(townAction,&townStocks[townAction],slot,it,price);}
 if(slot>=ITEM_SLOTS)return SHOP_INVALID;*it=townInventory.items[slot];return shop_service_quote(townService(),it,price);
}
static ROM_CODE unsigned townToken(const Item *it,unsigned price){
 const u8*p=(const u8*)it;unsigned h=price^townAction;for(unsigned i=0;i<sizeof *it;i++)h=(h^p[i])*16777619u;return h;
}
static unsigned townListCount(void){return townAction<VENDOR_COUNT?vendor_count(townAction,&townStocks[townAction]):ITEM_SLOTS;}
static ROM_CODE void townListMove(int direction){
 unsigned count=townListCount();Item it;unsigned price;if(!count)return;
 for(unsigned i=0;i<count;i++){townSlot=(townSlot+count+direction)%count;if(townQuote(townSlot,&it,&price)==SHOP_OK)return;}
}
static ROM_CODE void townListOpen(void){
 /* Both A and B dismiss result dialogs here, including failed viewing fees. */
 if(townAction==VENDOR_BOY&&!townWirtPaid){townMenuMode=0;townChoice=1;return;}
 townMenuMode=1;townSlot=0;Item it;unsigned price;
 if(townQuote(0,&it,&price)!=SHOP_OK)townListMove(1);
}
static ROM_CODE void openTownNpc(int npc){
 townNpc=npc;townChoice=townMenuMode=townResult=townSpeechRow=0;quickPage=TOWN_NPC;
 moving=0;attackActive=magicCasting=0;floorCached=0;
 /* Port healer contact is free and does not restore mana. */
 if(npc==6)playerHealth=PLAYER_MAX_HP;
 unsigned depth=dungeonFloorNumber==16?2:dungeonFloorNumber==17?6:dungeonFloorNumber==18?3:dungeonFloorNumber==19?15:dungeonFloorNumber+1;for(unsigned i=0;i<16;i++)if(floorRecords[i].visited&&depth<i+1)depth=i+1;
 portItemDepth=depth;
 int speech=campaignQuestContact(npc);if(speech>=0){townSpeechId=speech;townMenuMode=4;}
 premium_refresh(&townStocks[VENDOR_PREMIUM],&townPremium,campaignHeroes[playerClass].level,0);
}
static ROM_CODE unsigned townTopicCount(void){unsigned n=2;for(unsigned q=0;q<16;q++)if(campaignQuests.state[q]==2&&town_dialogue_topics[townNpc][q]>=0)n++;return n;}
static ROM_CODE int townTopicAt(unsigned row){for(unsigned q=0;q<16;q++)if(campaignQuests.state[q]==2&&town_dialogue_topics[townNpc][q]>=0){if(!row--)return q;}return -1;}
static ROM_CODE void townNpcInput(int pressed){
 if(townNpc==2&&townMenuMode==4&&(pressed&3)){quickPage=FIELD;floorCached=0;return;}
 if(pressed&2){if(!townMenuMode){quickPage=FIELD;floorCached=0;}else if(townMenuMode==2||townMenuMode==3)townListOpen();else if(townMenuMode==4){townMenuMode=6;townChoice=0;}else{townMenuMode=0;townChoice=0;}return;}
 if(townMenuMode==6){unsigned n=townTopicCount();if(pressed&64)townChoice=(townChoice+n-1)%n;if(pressed&128)townChoice=(townChoice+1)%n;if(pressed&1){if((unsigned)townChoice==n-1){townMenuMode=0;townChoice=0;}else{const TownDialogueNpc*npc=&town_dialogue_npcs[townNpc];int q=townChoice?townTopicAt(townChoice-1):-1;townSpeechId=q>=0?town_dialogue_topics[townNpc][q]:npc->gossip_count?town_dialogue_gossip[npc->gossip_first+(logicTicks%npc->gossip_count)]:npc->greeting;townSpeechRow=0;townMenuMode=4;}}return;}
 if(townMenuMode==2){if((pressed&64)&&townSpeechRow)townSpeechRow--;if(pressed&128)townSpeechRow++;}
 if(townMenuMode==4){if(pressed&1){townMenuMode=6;townChoice=0;return;}if((pressed&64)&&townSpeechRow)townSpeechRow--;if(pressed&128)townSpeechRow++;return;}
 if(townMenuMode==0){
  unsigned n=townOptionCount();if(pressed&64)townChoice=(townChoice+n-1)%n;if(pressed&128)townChoice=(townChoice+1)%n;
  if(!(pressed&1))return;unsigned choice=townOption(townChoice);
  if(choice==9){quickPage=FIELD;floorCached=0;return;}
  if(choice==10){townChoice=0;townMenuMode=6;return;}
  townAction=choice;
  if(choice==VENDOR_BOY&&!townWirtPaid){townMenuMode=5;return;}
  townListOpen();return;
 }
 if(townMenuMode==5){if(pressed&1){if(purse<50){townResult=SHOP_NO_GOLD;townMenuMode=3;}else{purse-=50;townWirtPaid=1;townListOpen();}}return;}
 if(townMenuMode==3){if(pressed&1)townListOpen();return;}
 if(townMenuMode==1){
  if(pressed&64)townListMove(-1);if(pressed&128)townListMove(1);
  if(pressed&1){Item it;unsigned price;if(townQuote(townSlot,&it,&price)==SHOP_OK){townQuotePrice=price;townQuoteHash=townToken(&it,price);townMenuMode=2;townSpeechRow=0;}}
  return;
 }
 if(townMenuMode==2&&(pressed&1)){
  Item it;unsigned price;townResult=townQuote(townSlot,&it,&price);
  if(townResult==SHOP_OK&&townToken(&it,price)!=townQuoteHash)townResult=SHOP_INVALID;
  GameGold gold=purse;
  if(townResult==SHOP_OK){
   if(townAction==VENDOR_PREMIUM)townResult=premium_buy(&townStocks[1],&townPremium,townSlot,&townInventory,&gold,1);
   else if(townAction<VENDOR_COUNT)townResult=vendor_buy(townAction,&townStocks[townAction],townSlot,&townInventory,&gold,1);
   else townResult=shop_service(townService(),townSlot,&townInventory,&gold,1);
  }
  if(townResult==SHOP_OK){purse=gold;campaignApplyHero();audioPlay(AUDIO_ITEM,AUDIO_WORLD);}
  townMenuMode=3;
 }
}
