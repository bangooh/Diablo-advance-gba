/* Gharbad and Zhar. Keep dialogue, hostility, and any owed death drop in
 * the existing quest stage. Only the deterministic home is needed at runtime. */
enum { TALKERS_SLOT=78, TALKERS_PENDING=128 };
static u16 talkersHome;
extern unsigned game_spell_book(uint32_t seed,unsigned depth);

static ROM_CODE unsigned talkersQuest(void){
 return dungeonFloorNumber==3?2:dungeonFloorNumber==7?3:0;
}
static ROM_CODE unsigned talkersType(unsigned q){
 return q==2?CAMPAIGN_MONSTER_GHARBAD_THE_WEAK:CAMPAIGN_MONSTER_ZHAR_THE_MAD;
}
static ROM_CODE int talkersProtected(int i){
 if(i!=TALKERS_SLOT)return 0;
 unsigned q=talkersQuest();
 return q&&enemies[i].type==talkersType(q)&&campaignQuests.state[q]&&
  campaignQuests.state[q]<3&&campaignQuests.stage[q]<(q==2?7:3);
}

/* The shoulder-view terrain has no transmission-room IDs. Build one shelf
 * for Zhar on a continuous strip of floor in his room, never across a door.
 * Keep it even after his death so prop indices and saved spent bits agree. */
static ROM_CODE void talkersProps(void){
 unsigned q=talkersQuest();
 talkersHome=0;
 if(!q||!campaignQuests.state[q])return;
 talkersHome=questSite(0x47484152u+q,q==3?2:1);
 if(q!=3||!talkersHome)return;
 static const signed char dx[]={0,1,0,-1},dz[]={-1,0,1,0};
 int sx=talkersHome%80,sz=talkersHome/80;
 unsigned shelf=0,best=0;
 for(unsigned d=0;d<4;d++)for(int r=1;r<=4;r++){
  int x=sx+dx[d]*r,z=sz+dz[d]*r;
  if(x<1||x>78||z<1||z>78)break;
  unsigned cell=z*80+x;
  if(dungeonCells[cell]!=1||!canStand(questX(cell),questZ(cell))||
     propBlocks(questX(cell),questZ(cell),64))break;
  if(r<2)continue;
  /* The A button tries doors before props. Prefer a shelf where there
   * is no competing door even when approached from the room's edge. */
  int wall=!dungeonCells[(z+dz[d])*80+x+dx[d]],door=0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(dungeonCells[cell+j*80+i]==2)door=1;
  unsigned score=1+wall+2*!door;
  if(score>best||(score==best&&wall)){shelf=cell;best=score;}
  if(wall)break;
 }
 if(shelf)addWorldProp(questX(shelf),questZ(shelf),PROP_ZHAR_SHELF);
}
static ROM_CODE void talkersActors(void){
 unsigned q=talkersQuest();
 if(talkersHome&&q&&campaignQuests.state[q]&&campaignQuests.state[q]!=3)
  questActor(TALKERS_SLOT,talkersType(q),talkersHome);
}

/* Prevent a neutral speaker from covering a gift, and never place it behind
 * a diagonal wall. The shared drop helper owns both allocation and publication. */
static ROM_CODE int talkersDrop(const Item*it,int x,int z){
 for(int r=1;r<=3;r++)for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
  if(absi(dx)!=r&&absi(dz)!=r)continue;
  int tx=x+dx*256,tz=z+dz*256;
  if(!canStand(tx,tz)||propBlocks(tx,tz,40)||!terrainPath(x,z,tx,tz,40))continue;
  if(dx&&dz&&(!canStand(x,tz)||!canStand(tx,z)))continue;
  int free=1;
  for(unsigned j=0;j<DROP_LIMIT;j++)if(dungeonDrops[j].kind&&distanceSq(tx,tz,dungeonDrops[j].x,dungeonDrops[j].z)<128*128){free=0;break;}
  if(free)return campaignQuestDrop(it,tx,tz);
 }
 return 0;
}
static ROM_CODE int talkersGift(unsigned q,const Enemy*m){
 unsigned level=2*(dungeonFloorNumber+1),kind=q==3?ITEM_BOOK_FIRE:item_candidate(item_seed(campaignSeed^0x67686172u),level);
 unsigned seed=item_seed(campaignSeed^0x71756573u^q^(campaignQuests.stage[q]*0x34343u));
 portItemDepth=dungeonFloorNumber+1;
 Item it=item_create_level(kind?kind:ITEM_SHORT_SWORD,seed,level);
 if(q==2)item_generate_magic(&it,level,1);
 else{
  it.flags&=127;
  /* A scroll-only spell cannot become a valid book just by clearing its flag. */
  if(!item_valid(&it))it.flags=game_spell_book(seed,portItemDepth);
 }
 if(!item_valid(&it)||!talkersDrop(&it,m->x,m->z))return 0;
 audioPlay(AUDIO_ITEM,AUDIO_WORLD);return 1;
}
static ROM_CODE int talkersTalk(int i){
 if(!talkersProtected(i)||playerHealth<=0)return 0;
 Enemy*m=&enemies[i];
 if(m->health<=0||absi((px>>8)-(m->x>>8))>1||absi((pz>>8)-(m->z>>8))>1||!questSeen(i))return 0;
 unsigned q=talkersQuest(),s=campaignQuests.stage[q];
 if((q==2&&s==2)||(q==3&&!s)){
  if(!talkersGift(q,m)){questNotice("NO DROP SPACE");return 1;}
 }
 campaignQuests.state[q]=2;
 if(!(s&1))campaignQuests.stage[q]=s+1;
 m->heading=direction(px-m->x,pz-m->z);
 if(q==2){
  if(s==6)questNotice("GHARBAD ATTACKS");
  else if(s==4)questNotice("GHARBAD IS STILL WORKING");
  else if(s==2)questNotice("GHARBAD OFFERS A GIFT");
  else questNotice("GHARBAD BEGS FOR MERCY");
 }else questNotice(s==2?"ZHAR ATTACKS":"ZHAR OFFERS A BOOK");
 return 1;
}
static ROM_CODE int talkersUse(int index){
 WorldProp*p=&worldProps[index];
 if(p->kind!=PROP_ZHAR_SHELF)return 0;
 if(inTown||dungeonFloorNumber!=7||playerHealth<=0||(spentProps&(1u<<index)))return 1;
 unsigned seed=item_seed(campaignSeed^0x5a484152u^talkersHome);
 portItemDepth=8;
 Item book=item_create(ITEM_BOOK_FIRE,seed);book.flags=game_spell_book(seed,8);
 if(!campaignQuestDrop(&book,px,pz)){questNotice("NO DROP SPACE");return 1;}
 spentProps|=1u<<index;floorCached=0;audioPlay(AUDIO_ITEM,AUDIO_WORLD);
 /* No other shelf is bound to this quest. An unseen or dead mage cannot react. */
 if(talkersProtected(TALKERS_SLOT)&&enemies[TALKERS_SLOT].health>0&&questSeen(TALKERS_SLOT)){
  campaignQuests.state[3]=2;campaignQuests.stage[3]=3;questNotice("ZHAR ATTACKS");
 }else questNotice("A SPELL BOOK");
 return 1;
}

/* The death award is distinct from each conversation gift. Keep the pending
 * flag until the item exists on the ground, including across Flash reloads. */
static ROM_CODE void talkersReward(unsigned q){
 if(!(campaignQuests.stage[q]&TALKERS_PENDING)||playerHealth<=0)return;
 int slot=1;while(slot<DROP_LIMIT&&dungeonDrops[slot].kind)slot++;
 if(slot==DROP_LIMIT)return;
 const Enemy*m=&enemies[TALKERS_SLOT];
 int x=m->x,z=m->z;
 if(!x||!z||m->type!=talkersType(q)){if(!talkersHome)return;x=questX(talkersHome);z=questZ(talkersHome);}
 portItemDepth=dungeonFloorNumber+1;
 Item it=questRewardItem(q);
 if(!item_valid(&it)||(!campaignQuestDrop(&it,x,z)&&!campaignQuestDrop(&it,px,pz)))return;
 campaignQuests.stage[q]&=63;
 audioPlay(AUDIO_ITEM,AUDIO_WORLD);
}
static ROM_CODE void talkersKilled(int i){
 if(i!=TALKERS_SLOT||inTown)return;
 unsigned q=talkersQuest();
 if(!q||enemies[i].type!=talkersType(q)||campaignQuests.state[q]!=2||
    campaignQuests.stage[q]!=(q==2?7:3))return;
 campaignQuests.state[q]=3;campaignQuests.stage[q]=TALKERS_PENDING|(q==2?8:4);
 talkersReward(q);
 if(campaignQuests.stage[q]&TALKERS_PENDING)questNotice("MAKE ROOM FOR YOUR REWARD");
 else questNotice(q==2?"GHARBAD DEFEATED":"ZHAR DEFEATED");
}
static ROM_CODE void talkersStep(void){
 unsigned q=talkersQuest();
 if(!q||!campaignQuests.state[q]||playerHealth<=0)return;
 unsigned stage=campaignQuests.stage[q];
 if(campaignQuests.state[q]==3){
  if((stage&TALKERS_PENDING)&&!(logicTicks&7))talkersReward(q);
  return;
 }
 if((stage&1)&&talkersProtected(TALKERS_SLOT)&&enemies[TALKERS_SLOT].health>0&&!questSeen(TALKERS_SLOT))
  campaignQuests.stage[q]++;
}
