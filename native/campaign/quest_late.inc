/* Warlord of Blood (13) and Lachdanan (14/15). Coordinates are relative
 * to the native 8x7 macro room. See tools/campaign/build_quest_late.py. */
/* BEGIN Warlord.DUN */
static const u8 lateSteelLords[][2]={{2,2},{6,2},{10,2},{11,2},{13,4},{13,9},{2,10},{6,10},{10,10},{11,10}};
static const u8 lateRacks[][3]={{5,2,PROP_WAR_WEAPON},{8,2,PROP_WAR_WEAPON},{2,3,PROP_WAR_ARMOR},{2,9,PROP_WAR_ARMOR},{5,10,PROP_WAR_WEAPON},{8,10,PROP_WAR_WEAPON}};
/* END Warlord.DUN */
enum { LATE_ACTOR=78, LATE_REWARD=128 };
/* The three floors cannot be resident together. The home on level 15
 * denotes the elixir site. The two guard sites are only for legacy terrain. */
static u16 lateHome,lateLegacyGuard[2];
static ROM_CODE int lateInside(int x,int z){
 if(inTown||dungeonFloorNumber!=12||!questNativeRooms()||!campaignWarlordOrigin||!campaignQuests.state[11])return 0;
 int dx=x-campaignWarlordOrigin%80,dz=z-campaignWarlordOrigin/80;
 return dx>=-2&&dz>=-2&&dx<20&&dz<18;
}
static ROM_CODE void lateProps(void){
 lateHome=0;
 if(inTown)return;
 if(dungeonFloorNumber==13&&campaignQuests.state[4])lateHome=questSite(0x4c414348u,1);
 if(dungeonFloorNumber==14&&campaignQuests.state[4])lateHome=questSite(0x474f4c44u,2);
 if(dungeonFloorNumber!=12||!campaignQuests.state[11])return;
 unsigned origin=questNativeRooms()?campaignWarlordOrigin:0,book=questSite(0x424f4e45u+11,1);
 if(book)addWorldProp(questX(book),questZ(book),PROP_WARLORD_BOOK);
 lateHome=origin?origin+7*80+6:questSite(0x5741524cu,1);
 for(unsigned i=0;i<sizeof lateRacks/sizeof lateRacks[0];i++){
  const u8*v=lateRacks[i];
  unsigned cell=origin?origin+v[1]*80+v[0]:questSite(0x57415252u+i,1);
  if(cell)addWorldProp(questX(cell),questZ(cell),v[2]);
 }
 if(!origin)for(unsigned i=0;i<2;i++)lateLegacyGuard[i]=questSite(0x57415247u+i,1);
}
static ROM_CODE void lateActors(void){
 if(inTown||!lateHome)return;
 if(dungeonFloorNumber==13&&campaignQuests.state[4]&&campaignQuests.state[4]!=3)
  questActor(LATE_ACTOR,CAMPAIGN_MONSTER_LACHDANAN,lateHome);
 if(dungeonFloorNumber!=12||!campaignQuests.state[11])return;
 if(questNativeRooms()&&campaignWarlordOrigin){
  for(unsigned i=0;i<sizeof lateSteelLords/sizeof lateSteelLords[0];i++){
   const u8*v=lateSteelLords[i];
   questActor(i,CAMPAIGN_MONSTER_STEEL_LORD,campaignWarlordOrigin+v[1]*80+v[0]);
  }
 }else for(unsigned i=0;i<2;i++)if(lateLegacyGuard[i])
  questActor(i,CAMPAIGN_MONSTER_STEEL_LORD,lateLegacyGuard[i]);
 if(campaignQuests.state[11]!=3)questActor(LATE_ACTOR,CAMPAIGN_MONSTER_WARLORD_OF_BLOOD,lateHome);
}
static ROM_CODE int lateProtected(int i){
 if(inTown||i!=LATE_ACTOR)return 0;
 if(dungeonFloorNumber==13)return enemies[i].type==CAMPAIGN_MONSTER_LACHDANAN;
 return dungeonFloorNumber==12&&enemies[i].type==CAMPAIGN_MONSTER_WARLORD_OF_BLOOD&&campaignQuests.stage[11]<2;
}
static ROM_CODE int lateHasSpace(void){
 for(int i=1;i<DROP_LIMIT;i++)if(!dungeonDrops[i].kind)return 1;
 return 0;
}
/* A blocking rack or a surrendering actor must not cover its own drop. */
static ROM_CODE int lateNearDrop(const Item*it,int x,int z){
 if(!lateHasSpace())return 0;
 for(int r=1;r<=3;r++)for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
  if(absi(dx)!=r&&absi(dz)!=r)continue;
  int xx=x+dx*256,zz=z+dz*256;
  if(!canStand(xx,zz)||propBlocks(xx,zz,40)||!terrainPath(x,z,xx,zz,40))continue;
  int free=1;
  for(unsigned i=0;i<DROP_LIMIT;i++)if(dungeonDrops[i].kind&&distanceSq(xx,zz,dungeonDrops[i].x,dungeonDrops[i].z)<128*128){free=0;break;}
  if(free)return campaignQuestDrop(it,xx,zz);
 }
 return 0;
}
/* A full floor delays the deterministic extra item, never overwrites drops.
 * Lachdanan's guaranteed Veil has a separate, atomic hand-in below. */
static ROM_CODE void lateReward(unsigned q){
 if(!(campaignQuests.stage[q]&LATE_REWARD)||playerHealth<=0||!lateHasSpace())return;
 const Enemy*m=&enemies[LATE_ACTOR];
 unsigned type=q==4?CAMPAIGN_MONSTER_LACHDANAN:CAMPAIGN_MONSTER_WARLORD_OF_BLOOD;
 int x=px,z=pz;
 if(m->type==type&&m->x&&m->z){x=m->x;z=m->z;}
 else if(lateHome){x=questX(lateHome);z=questZ(lateHome);}
 portItemDepth=dungeonFloorNumber+1;
 Item it=questRewardItem(q);
 if(!item_valid(&it)||(!campaignQuestDrop(&it,x,z)&&!campaignQuestDrop(&it,px,pz)))return;
 campaignQuests.stage[q]&=63;
 audioPlay(AUDIO_ITEM,AUDIO_WORLD);
}
static ROM_CODE int lateTalk(int i){
 if(inTown||dungeonFloorNumber!=13||i!=LATE_ACTOR||!lateProtected(i)||!campaignQuests.state[4]||
    campaignQuests.state[4]==3||playerHealth<=0)return 0;
 Enemy*m=&enemies[i];
 if(m->health<=0||absi((px>>8)-(m->x>>8))>1||absi((pz>>8)-(m->z>>8))>1||!questSeen(i))return 0;
 m->heading=direction(px-m->x,pz-m->z);
 if(!campaignQuests.stage[4]){
  campaignQuests.state[4]=2;campaignQuests.stage[4]=1;
  questNotice("FIND GOLDEN ELIXIR ON 15");return 1;
 }
 int slot=questBag(ITEM_GOLDEN_ELIXIR);
 if(slot<0){questNotice("BRING THE GOLDEN ELIXIR");return 1;}
 Item veil=item_create(ITEM_VEIL_OF_STEEL,item_seed(campaignSeed^0x5645494cu));
 if(!item_make_unique(&veil,6)||!lateNearDrop(&veil,m->x,m->z)){questNotice("NO DROP SPACE");return 1;}
 townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};
 campaignQuests.state[4]=3;campaignQuests.stage[4]=LATE_REWARD|3;
 /* Play the departure once without treating the neutral NPC as a combat kill. */
 m->health=0;state(m,DEATH);
 questNotice("VEIL OF STEEL");audioPlay(AUDIO_ITEM,AUDIO_WORLD);
 return 1;
}
static ROM_CODE int lateRack(const WorldProp*p){
 unsigned seed=item_seed(campaignSeed^0x57415252u^(((p->x>>8)+(p->z>>8)*80)*0x4751u));
 int type=p->kind==PROP_WAR_ARMOR?9:(int)(1+seed%4);
 u8 choices[ITEM_COUNT];unsigned count=0;
 for(unsigned k=1;k<ITEM_COUNT;k++){
  const BaseItemDef*b=item_base(k);
  if(item_defs[k].weight&&b&&b->min_level<=26&&b->type==type)choices[count++]=k;
 }
 if(!count)return 0;
 Item it=item_create_level(choices[seed%count],seed,26);item_generate_magic(&it,26,1);
 return item_valid(&it)&&lateNearDrop(&it,p->x,p->z);
}
static ROM_CODE int lateUse(int index){
 WorldProp*p=&worldProps[index];
 if(p->kind!=PROP_WARLORD_BOOK&&p->kind!=PROP_WAR_ARMOR&&p->kind!=PROP_WAR_WEAPON)return 0;
 if(inTown||dungeonFloorNumber!=12||!campaignQuests.state[11]||playerHealth<=0||(spentProps&(1u<<index)))return 1;
 if(p->kind==PROP_WARLORD_BOOK){
  if(campaignQuests.stage[11])return 1;
  campaignQuests.state[11]=2;campaignQuests.stage[11]=1;
  if(questNativeRooms()&&campaignWarlordOrigin)questRebuildRoom();
  questNotice("WARLORD OF BLOOD");
 }else{
  if(!campaignQuests.stage[11]){questNotice("READ THE BOOK FIRST");return 1;}
  if(!lateRack(p)){questNotice("NO DROP SPACE");return 1;}
  questNotice(p->kind==PROP_WAR_ARMOR?"ARMOR STAND":"WEAPON RACK");
 }
 spentProps|=1u<<index;p->age=PROP_ANIMATION;
 audioPlay(AUDIO_PROP_OPEN,AUDIO_WORLD);return 1;
}
static ROM_CODE void lateKilled(int i){
 if(inTown||dungeonFloorNumber!=12||i!=LATE_ACTOR||enemies[i].type!=CAMPAIGN_MONSTER_WARLORD_OF_BLOOD||
    campaignQuests.state[11]!=2||campaignQuests.stage[11]!=2)return;
 campaignQuests.state[11]=3;campaignQuests.stage[11]=LATE_REWARD|3;
 lateReward(11);
 questNotice((campaignQuests.stage[11]&LATE_REWARD)?"MAKE ROOM FOR YOUR REWARD":"WARLORD DEFEATED");
}
static ROM_CODE void lateElixir(void){
 if(campaignQuests.state[4]!=2||campaignQuests.stage[4]!=1||!lateHome||!lateHasSpace())return;
 Item it=item_create(ITEM_GOLDEN_ELIXIR,item_seed(campaignSeed^0x454c4958u));
 if(campaignQuestDrop(&it,questX(lateHome),questZ(lateHome)))campaignQuests.stage[4]=2;
}
static ROM_CODE void lateEnter(void){
 if(inTown||dungeonFloorNumber<12||dungeonFloorNumber>14)return;
 if(dungeonFloorNumber==14){lateElixir();return;}
 unsigned q=dungeonFloorNumber==12?11:4;
 if(!campaignQuests.state[q])return;
 if(q==11)for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind==PROP_WARLORD_BOOK){
  if(campaignQuests.stage[q])spentProps|=1u<<i;
  else spentProps&=~(1u<<i);
 }
 if(campaignQuests.state[q]==3){lateReward(q);return;}
 /* Pre-quest archives may have stored a dead regular enemy in slot 78.
  * Repair just the quest actor. Never recreate killed guards on revisit. */
 unsigned type=q==11?CAMPAIGN_MONSTER_WARLORD_OF_BLOOD:CAMPAIGN_MONSTER_LACHDANAN;
 if(lateHome&&(enemies[LATE_ACTOR].type!=type||enemies[LATE_ACTOR].health<=0))
  questActor(LATE_ACTOR,type,lateHome);
}
static ROM_CODE void lateStep(void){
 if(inTown||playerHealth<=0)return;
 if(dungeonFloorNumber==12&&campaignQuests.stage[11]==1&&
    enemies[LATE_ACTOR].type==CAMPAIGN_MONSTER_WARLORD_OF_BLOOD&&
    enemies[LATE_ACTOR].health>0&&questSeen(LATE_ACTOR)){
  campaignQuests.stage[11]=2;questNotice("THE WARLORD ATTACKS");
 }
 if(logicTicks&7)return;
 if(dungeonFloorNumber==14)lateElixir();
 else if(dungeonFloorNumber==13)lateReward(4);
 else if(dungeonFloorNumber==12)lateReward(11);
}
