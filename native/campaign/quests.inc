/* Native selection/contact gates; renderer and inventory adapters stay local.
 * Reward publication is atomic: no quest item is consumed on allocation failure. */
static ROM_CODE void campaignQuestInit(unsigned seed){
 CampaignQuests*q=&campaignQuests;*q=(CampaignQuests){0};
 questWorldVersion=3;q->state[6]=item_seed(seed^0x51524731u)%3!=0;
 q->state[14]=q->state[15]=q->state[5]=1;
 q->state[11]=item_seed(seed^0x51524734u)%2==0;q->state[12]=item_seed(seed^0x51524730u)%2;q->state[13]=!q->state[12];
 q->state[0]=item_seed(seed^0x51524732u)%3!=1;q->stage[0]=q->state[0]?0:2;
 q->state[10]=item_seed(seed^0x51524733u)%3!=2;q->state[9]=item_seed(seed^0x51524732u)%3!=2;
 q->state[2]=item_seed(seed^0x51524731u)%3!=2;q->state[3]=item_seed(seed^0x51524733u)%3!=1;
 q->state[1]=item_seed(seed^0x51524733u)%3!=0;q->state[7]=item_seed(seed^0x51524731u)%3!=1;
 q->state[8]=item_seed(seed^0x51524732u)%3!=0;q->state[4]=item_seed(seed^0x51524734u)%2!=0;
}
static ROM_CODE int campaignQuestCount(void){int n=0;for(unsigned q=0;q<16;q++)n+=campaignQuests.state[q]>=2;return n;}
static ROM_CODE int campaignQuestAt(unsigned row){for(unsigned q=0;q<16;q++)if(campaignQuests.state[q]>=2){if(!row--)return q;}return -1;}
static ROM_CODE int campaignQuestDrop(const Item*it,int x,int z){
 int slot=-1;for(int i=1;i<DROP_LIMIT;i++)if(!dungeonDrops[i].kind){slot=i;break;}
 if(slot<0)return 0;int record=townFreeDropRecord();if(record<0)return 0;
 for(int r=0;r<=3;r++)for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
  int xx=x+dx*256,zz=z+dz*256;if(!canStand(xx,zz)||!terrainPath(x,z,xx,zz,0))continue;int free=1;
  for(int i=0;i<DROP_LIMIT;i++)if(dungeonDrops[i].kind&&distanceSq(xx,zz,dungeonDrops[i].x,dungeonDrops[i].z)<128*128)free=0;
  if(!free)continue;townDropItems[record]=*it;dungeonDrops[slot]=(DungeonDrop){xx,zz,1,8+record};dungeonDropCount++;return 1;
 }return 0;
}
static ROM_CODE int campaignQuestHasItem(unsigned kind){
 for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind==kind)return 1;
 for(unsigned i=0;i<TOWN_ITEM_POOL;i++)if(townDropItems[i].kind==kind){
  unsigned id=i+8;for(unsigned j=0;j<DROP_LIMIT;j++)if(dungeonDrops[j].kind==id||townFloorDrops[j].kind==id)return 1;
  for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)for(unsigned j=0;j<DROP_LIMIT;j++)if(floorRecords[f].drops[j].kind==id)return 1;
 }return 0;
}
#include "mushroom.inc"
#include "quest_world.inc"
static ROM_CODE void campaignQuestEnter(void){
 questAfterRestore();
 campaignMushroomEnter();
 if(inTown||dungeonFloorNumber>=16)return;campaignQuests.visited|=1u<<dungeonFloorNumber;
 unsigned q=dungeonFloorNumber==4?0:dungeonFloorNumber==9?10:16;
 if(q==16||!campaignQuests.state[q]||campaignQuests.state[q]==3)return;
 unsigned kind=q?ITEM_ANVIL_OF_FURY:ITEM_MAGIC_ROCK;
 if(campaignQuestHasItem(kind))return;
 Item it=item_create(kind,item_seed(campaignSeed^(q?0x414e564cu:0x524f434bu)));
 if(q){if(campaignAnvilCell)campaignQuestDrop(&it,(campaignAnvilCell%80)*256+128,(campaignAnvilCell/80)*256+128);return;}
 unsigned start=item_seed(campaignSeed^0x524f434bu)%6400;
 for(unsigned n=0;n<6400;n++){
  unsigned c=(start+n)%6400;int x=c%80,z=c/80;if(x<2||z<2||x>=78||z>=78)continue;
  int dx=x-(dungeonSpawnX>>8),dz=z-(dungeonSpawnZ>>8);if(dx>=-5&&dx<=5&&dz>=-5&&dz<=5)continue;
  dx=x-dungeonDownX;dz=z-dungeonDownZ;if(dx>=-5&&dx<=5&&dz>=-5&&dz<=5)continue;
  int ok=1;for(int zz=-2;zz<=2&&ok;zz++)for(int xx=-2;xx<=2;xx++)if(!dungeonCells[(z+zz)*80+x+xx]){ok=0;break;}
  if(ok&&!questReserved(x,z)&&campaignQuestDrop(&it,x*256+128,z*256+128))return;
 }
}
static ROM_CODE int campaignQuestTrade(unsigned q,unsigned level,unsigned kind,unsigned reward,unsigned unique,int first,int done){
 CampaignQuests*p=&campaignQuests;if(!(p->visited&(1u<<(level-1)))||!p->state[q]||p->state[q]==3)return -1;
 if(!p->stage[q]){if(q==10&&!(p->stage[0]==2||(p->state[0]==2&&p->stage[0]==1)))return -1;p->state[q]=2;p->stage[q]=1;return first;}
 int slot=-1;for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind==kind){slot=i;break;}if(slot<0)return -1;
 Item it=item_create(reward,item_seed(campaignSeed^(q?0x47524953u:0x454d5059u)));
 if(!item_make_unique(&it,unique)||!campaignQuestDrop(&it,px,pz)){showPickup("NO DROP SPACE");return first;}
 townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};p->state[q]=3;p->stage[q]=q==7?3:2;audioPlay(AUDIO_ITEM,AUDIO_WORLD);return done;
}
static ROM_CODE int campaignQuestContact(unsigned npc){
 if(!inTown||playerHealth<=0)return -1;CampaignQuests*q=&campaignQuests;
 int early=earlyTown(npc);if(early>=0)return early;
 int mushroom=campaignMushroomContact(npc);if(mushroom>=0)return mushroom;
 if(npc==7){
  if(q->state[15]==3&&q->stage[15]==7){q->stage[15]=8;return town_dialogue_notice[22];}
  if(q->stage[15]<2)for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind==ITEM_STAFF_OF_LAZARUS){townInventory.items[i]=(Item){.kind=ITEM_EMPTY};q->state[15]=2;q->stage[15]=2;return town_dialogue_notice[21];}
 }
 if(npc==0){
  int r=campaignQuestTrade(0,4,ITEM_MAGIC_ROCK,ITEM_EMPYREAN_BAND,2,town_dialogue_notice[1],town_dialogue_notice[2]);if(r>=0)return r;
  return campaignQuestTrade(10,9,ITEM_ANVIL_OF_FURY,ITEM_GRISWOLDS_EDGE,8,town_dialogue_notice[4],town_dialogue_notice[5]);
 }
 if(npc==6&&q->state[13]==3&&q->stage[13]==2){Item ring=item_create(ITEM_RING_OF_TRUTH,item_seed(campaignSeed^0x57415452u));if(item_make_unique(&ring,4)&&campaignQuestDrop(&ring,px,pz)){q->stage[13]=3;return town_dialogue_notice[19];}showPickup("NO DROP SPACE");return -1;}
 if(npc==6&&(q->visited&1)&&q->state[13]==1){q->state[13]=2;q->stage[13]=1;campaignWaterQuestState=2;return town_dialogue_notice[18];}
 if(npc==1&&q->state[12]==3&&q->kingTold!=2){q->kingTold=2;return town_dialogue_notice[17];}
 if(npc==1&&q->state[12]&&(q->visited&10)&&!q->kingTold){q->kingTold=1;q->state[12]=2;q->stage[12]=1;return town_dialogue_notice[16];}
 return -1;
}

static ROM_CODE void campaignWaterPopulation(void){
 for(unsigned i=0;i<sizeof questWaterGuards/3;i++){const u8*v=questWaterGuards[i];Enemy*m=&enemies[i];m->x=v[0]*256+128;m->z=v[1]*256+128;m->type=v[2];m->health=m->maxHealth=campaignHP(m->type);m->wait=20;}
}
static ROM_CODE void campaignQuestKilled(int killed){
 if(killed==79&&dungeonFloorNumber==1)earlyKilled(killed);
 if(killed==78){
  if(dungeonFloorNumber==3||dungeonFloorNumber==7)talkersKilled(killed);
  else if(dungeonFloorNumber==12)lateKilled(killed);
 }
 campaignMushroomKilled(killed);
 if(!inTown&&dungeonFloorNumber==18&&campaignQuests.state[12]==2&&enemies[79].health<=0){campaignQuests.state[12]=3;campaignQuests.stage[12]=2;campaignQuests.rewardX=enemies[79].x;campaignQuests.rewardZ=enemies[79].z;campaignQuestRewards();}
 if(!inTown&&dungeonFloorNumber==19&&campaignQuests.state[15]!=3&&enemies[36].type==CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS&&enemies[36].health<=0){campaignQuests.state[15]=3;campaignQuests.stage[15]=7;campaignQuests.state[5]=2;}
 if(inTown||dungeonFloorNumber!=16||campaignQuests.state[13]!=2)return;
 for(unsigned i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0)return;
 campaignQuests.state[13]=3;campaignQuests.stage[13]=2;campaignWaterQuestState=3;
}

static ROM_CODE void campaignBonePopulation(void){
 for(unsigned i=0;i<sizeof questBoneGuards/3;i++){const u8*v=questBoneGuards[i];Enemy*m=&enemies[i];m->x=v[0]*256+128;m->z=v[1]*256+128;m->type=v[2];m->health=m->maxHealth=campaignHP(m->type);m->wait=20;}
}

static ROM_CODE void campaignKingPopulation(void){
 for(unsigned i=0;i<sizeof questKingGuards/3;i++){const u8*v=questKingGuards[i];Enemy*m=&enemies[i];m->x=v[0]*256+128;m->z=v[1]*256+128;m->type=v[2];m->health=m->maxHealth=campaignHP(m->type);m->wait=20;}
 Enemy*m=&enemies[79];m->x=19*256+128;m->z=31*256+128;m->type=CAMPAIGN_MONSTER_SKELETON_KING;m->health=m->maxHealth=campaignHP(m->type);m->wait=20;if(campaignQuests.state[12]==3)m->health=0;
}
static ROM_CODE void campaignQuestRewards(void){
 if(inTown||dungeonFloorNumber!=18||campaignQuests.state[12]!=3||campaignQuests.stage[12]!=2)return;
 Item crown=item_create(ITEM_THE_UNDEAD_CROWN,item_seed(campaignSeed^0x4b494e47u));if(item_make_unique(&crown,1)&&campaignQuestDrop(&crown,campaignQuests.rewardX,campaignQuests.rewardZ))campaignQuests.stage[12]=3;
}

static ROM_CODE int campaignQuestProtectedSpecial(int i){
 if(i==78){
  if(dungeonFloorNumber==3||dungeonFloorNumber==7)return talkersProtected(i);
  if(dungeonFloorNumber==12||dungeonFloorNumber==13)return lateProtected(i);
 }
 if(i==79&&dungeonFloorNumber==3)return earlyProtected(i);
 if(inTown||dungeonFloorNumber!=19||campaignQuests.stage[15]>=6)return 0;
 unsigned t=enemies[i].type;return t==CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS||t==CAMPAIGN_MONSTER_RED_VEX||t==CAMPAIGN_MONSTER_BLACKJADE;
}
static inline int campaignQuestProtected(int i){
 /* Only scripted slots 78/79 can be protected outside the Vile Betrayer map. */
 return (i>=78||dungeonFloorNumber==19)&&campaignQuestProtectedSpecial(i);
}
static ROM_CODE void campaignVilePopulation(void){
 for(unsigned i=0;i<sizeof questVileGuards/3;i++){const u8*v=questVileGuards[i];Enemy*m=&enemies[i];m->x=v[0]*256+128;m->z=v[1]*256+128;m->type=v[2];m->health=m->maxHealth=campaignHP(m->type);m->wait=20;}
 static const u8 bosses[3][3]={{16,30,CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS},{24,29,CAMPAIGN_MONSTER_RED_VEX},{22,33,CAMPAIGN_MONSTER_BLACKJADE}};
 for(unsigned j=0;j<3;j++){Enemy*m=&enemies[36+j];m->x=bosses[j][0]*256+128;m->z=bosses[j][1]*256+128;m->type=bosses[j][2];m->health=m->maxHealth=campaignHP(m->type);m->wait=20;if(j==0&&campaignQuests.state[15]==3)m->health=0;}
}
static ROM_CODE void campaignQuestStep(void){
 if(inTown)return;
 switch(dungeonFloorNumber){
 case 1:earlyStep();return;
 case 3:case 7:talkersStep();return;
 case 12:case 13:case 14:lateStep();return;
 case 19:break;
 default:return;
 }
 if(campaignQuests.state[15]==3)return;
 if(campaignQuests.stage[15]==4){campaignQuests.vileGates|=8;campaignQuests.stage[15]=6;campaignPrepareVile();campaignFloorTiles();showPickup("ARCH-BISHOP LAZARUS");}
 else if((campaignQuests.vileGates&7)==3&&(px>>8)==19&&(pz>>8)==20){campaignQuests.vileGates|=4;campaignQuests.stage[15]=4;campaignPrepareVile();campaignFloorTiles();px=19*256+128;pz=30*256+128;fx=px*256;fz=pz*256;}
}

static ROM_CODE int campaignPortalCreate(int x,int z){
 if(inTown||playerHealth<=0)return 0;campaignQuests.portalFloor=dungeonFloorNumber+1;campaignQuests.portalX=x;campaignQuests.portalZ=z;return 1;
}
static ROM_CODE void campaignRestorePortal(void){
 magicPortal=campaignQuests.portalFloor&&(inTown||dungeonFloorNumber==campaignQuests.portalFloor-1);
 if(magicPortal){magicPortalX=inTown?49*256+128:campaignQuests.portalX;magicPortalZ=inTown?47*256+128:campaignQuests.portalZ;}
}
