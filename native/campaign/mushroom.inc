/* Black Mushroom transitions from pinned game-source/src/mushroom.inc. */
static ROM_CODE int campaignQuestItem(unsigned kind){
 for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind==kind)return i;return -1;
}
static ROM_CODE int campaignMushroomDrop(unsigned kind,int x,int z){
 Item it=item_create(kind,item_seed(campaignSeed^0x4d555348u^kind));return campaignQuestDrop(&it,x,z);
}
static ROM_CODE void campaignMushroomEnter(void){
 if(inTown||dungeonFloorNumber!=8||!campaignQuests.state[1]||campaignQuests.stage[1])return;
 for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind==PROP_MUSHROOM_PATCH){
  if(campaignQuestHasItem(ITEM_FUNGAL_TOME)||campaignMushroomDrop(ITEM_FUNGAL_TOME,worldProps[i].x+256,worldProps[i].z))campaignQuests.stage[1]=1;return;
 }
}
static ROM_CODE int campaignMushroomContact(unsigned npc){
 CampaignQuests*q=&campaignQuests;unsigned stage=q->stage[1];int slot=-1;
 if(!q->state[1]||q->state[1]==3)return -1;
 if(npc==3){
  if(stage<=1&&(slot=campaignQuestItem(ITEM_FUNGAL_TOME))>=0){townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};q->state[1]=2;q->stage[1]=2;return town_dialogue_notice[25];}
  if(stage==3&&(slot=campaignQuestItem(ITEM_BLACK_MUSHROOM))>=0){townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};q->stage[1]=4;return town_dialogue_notice[26];}
  if(stage==6&&campaignQuestItem(ITEM_SPECTRAL_ELIXIR)>=0){q->state[1]=3;q->stage[1]=7;return town_dialogue_notice[28];}
 }else if(npc==6&&stage==5&&(slot=campaignQuestItem(ITEM_BRAIN))>=0){
  if(!campaignMushroomDrop(ITEM_SPECTRAL_ELIXIR,px,pz)){showPickup("NO DROP SPACE");return town_dialogue_notice[29];}
  townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};q->stage[1]=6;return town_dialogue_notice[27];
 }
 return -1;
}
static ROM_CODE void campaignMushroomKilled(int i){
 if(inTown||campaignQuests.state[1]!=2||campaignQuests.stage[1]!=4)return;
 Enemy*m=&enemies[i];unsigned kind=m->type;
 if(kind==CAMPAIGN_MONSTER_THE_BUTCHER||kind==CAMPAIGN_MONSTER_SKELETON_KING||kind==CAMPAIGN_MONSTER_THE_DARK_LORD||kind>=97)return;
 if(campaignMushroomDrop(ITEM_BRAIN,m->x,m->z))campaignQuests.stage[1]=5;
}
