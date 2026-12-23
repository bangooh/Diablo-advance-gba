/* L1 data/decision rules adapted from Devilution monster.cpp.
 * Continuous world movement replaces the original isometric tile animation.
 * Animation and AI run at 20 Hz, independent of rendering speed. */
#define MONSTER_COUNT 80
#define START_SAFE_TILES (AWARENESS_TILES+1)
#define START_SAFE_RADIUS (START_SAFE_TILES*256)
enum { STAND,WALK,ATTACK,HIT,DEATH,SPECIAL };
enum { ZOMBIE, SKELETON, FALLEN, SCAVENGER };
enum { SKELETON_CAPTAIN_TYPE=5, CASTER_TEST_MIN=2*256, CASTER_TEST_MAX=5*256 };
typedef struct {
 int x,z,fromX,fromZ,toX,toZ;
 short health,maxHealth;
 u8 type,state,frame,clock,heading,wait,delayed,fear;
 u8 rally,healTries,corpse,flash;
} Enemy;
static ROM_CODE void settleCorpse(Enemy*m);
static Enemy enemies[MONSTER_COUNT];
static unsigned rng,logicRemainder,logicTicks,renderFrames;
static int playerHealth,kills,activeMonsters,renderedMonsters;
static unsigned randomN(unsigned n){rng=rng*1664525u+1013904223u;return n?(rng>>8)%n:0;}
static int absi(int n){return n<0?-n:n;}
static int distanceSq(int x,int z,int xx,int zz){x-=xx;z-=zz;return x*x+z*z;}
static int direction(int dx,int dz){
 int ax=absi(dx),az=absi(dz);
 if(ax*5<az*2)return dz>=0?0:128;
 if(az*5<ax*2)return dx>=0?64:192;
 return dz>=0?(dx>=0?32:224):(dx>=0?96:160);
}
static void state(Enemy*m,int st){m->state=st;m->frame=0;m->clock=0;}
static int occupied(int x,int z,int skip){
 if(!canStand(x,z))return 1;
 if(playerHealth>0&&distanceSq(x,z,px,pz)<150*150)return 1;
 for(int j=0;j<MONSTER_COUNT;j++)if(j!=skip&&enemies[j].health>0){
  Enemy*n=&enemies[j];int nx=n->state==WALK?n->toX:n->x,nz=n->state==WALK?n->toZ:n->z;
  if(distanceSq(x,z,nx,nz)<128*128)return 1;
 }return 0;
}
static FULL_WIDTH_ROM_CODE int startWalk(int i,int heading){
 Enemy*m=&enemies[i];
 for(int a=0;a<3;a++){
  int d=(heading+(a==1?32:a==2?-32:0))&255;
  int x=m->x+sine[d],z=m->z+sine[(d+64)&255];
  if(occupied(x,z,i)||!terrainPath(m->x,m->z,x,z,40))continue;
  m->heading=d;m->fromX=m->x;m->fromZ=m->z;m->toX=x;m->toZ=z;state(m,WALK);return 1;
 }return 0;
}
enum { MELEE_RANGE_SQ=360*360 };
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/gargoyle.inc"
#include "campaign/king_ai.inc"
#include "campaign/melee_ai.inc"
#include "campaign/rhino_ai.inc"
#include "campaign/sneak_ai.inc"
#include "campaign/storm_ai.inc"
#else
static int campaignHidden(const Enemy*m){return 0;}
static int campaignNoMissile(const Enemy*m){return 0;}
static int campaignNoStone(const Enemy*m){return 0;}
#endif
static void die(int i){
 Enemy*m=&enemies[i];m->health=0;state(m,DEATH);kills++;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(campaignAcid(monsterTypes[m->type].ai)){
  unsigned intelligence=campaignMonsterIntelligence[m->type];
  campaignAcidPool(m->x,m->z,intelligence,intelligence+1);
 }
 /* A requested Brain replaces this kill's regular reward. If the ground
  * is full the request stays pending and the roll is still consumed. */
 int brain=campaignQuests.state[1]==2&&campaignQuests.stage[1]==4&&m->type<CAMPAIGN_MONSTER_GHARBAD_THE_WEAK;
 campaignGainExperience(m->type);campaignQuestKilled(i);
 if(!brain)recordDungeonKill(i);
#else
 recordDungeonKill(i);
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(dungeonFloorNumber==15&&m->type==CAMPAIGN_MONSTER_THE_DARK_LORD){campaignEndingTicks=1;for(int j=0;j<MONSTER_COUNT;j++)if(j!=i&&enemies[j].health>0){enemies[j].health=0;state(&enemies[j],DEATH);}}
#endif
 for(int j=0;j<MONSTER_COUNT;j++){
  Enemy*n=&enemies[j];
  if(n->health>0&&monsterTypes[n->type].ai==FALLEN&&absi(n->x-m->x)<5*256&&absi(n->z-m->z)<5*256){
   n->fear=7;n->heading=direction(n->x-m->x,n->z-m->z);n->rally=0;
  }
 }
}
static ROM_CODE unsigned campaignHPShift(unsigned kind);
static ROM_CODE void hurtEnemy(int i,int damage){
 Enemy*m=&enemies[i];
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(campaignQuestProtected(i)||counselRelocating(m))return;
 unsigned shift=campaignHPShift(m->type);damage=(damage+((1u<<shift)-1))>>shift;
#endif
#if defined(QUARTER_R32_TEST) && QUARTER_R32_TEST
 damage=m->health;
#endif
 int remaining=(int)m->health-damage;m->health=remaining>0?remaining:0;m->flash=3;
 if(m->health<=0)die(i);else {
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(campaignSneak(m))campaignSneakReveal(m);
 if(counselor(m)){m->rally=SNEAK_VISIBLE;m->delayed=m->wait=0;}
 if(monsterTypes[m->type].ai==CAMPAIGN_AI_MEGA)m->rally=0;
 if(monsterTypes[m->type].ai==CAMPAIGN_AI_GARG){m->rally=1;m->healTries=0;}
#endif
 state(m,HIT);}
}
static int meleeCone(int dx,int dz){
 int f=(dx*sine[heading]+dz*sine[(heading+64)&255])>>8;
 int s=(dx*sine[(heading+64)&255]-dz*sine[heading])>>8;
 return f>0&&absi(s)<190;
}
static int meleeTarget(void){
 int target=-1,best=MELEE_RANGE_SQ;
 for(int i=0;i<MONSTER_COUNT;i++){
  Enemy*m=&enemies[i];if(m->health<=0)continue;
  int dx=m->x-px,dz=m->z-pz,ds=dx*dx+dz*dz;
  if(ds<best&&meleeCone(dx,dz)&&playerCanTarget(i,ds)){target=i;best=ds;}
 }
 return target;
}
static ROM_CODE void strike(void){
 int target=meleeSwingTarget;
 if(target<0)target=meleeTarget();
 else{
  const Enemy*m=&enemies[target];
  int dx=m->x-px,dz=m->z-pz,d=dx*dx+dz*dz;
  if(d>=MELEE_RANGE_SQ||!meleeCone(dx,dz)||!playerCanTarget(target,d))return;
 }
 if(target>=0){
  const MonsterType*t=&monsterTypes[enemies[target].type];
  int chance=75-t->armor+2*(1-t->level);
#if HW_FLOOR && CAMPAIGN_NATIVE
  const CampaignHero*h=&campaignHeroes[playerClass];chance=50+townEffects.stats[2]/2+h->level-t->armor+townEffects.to_hit+townEffects.armor_pierce+(playerClass==0?20:0);
#endif
  if(chance<5)chance=5;if(chance>95)chance=95;
  if((int)randomN(100)<chance){unsigned damage=1+randomN(4)+2*equippedUpgrade[playerClass];
#if HW_FLOOR && CAMPAIGN_NATIVE
   damage=townWeaponDamage(randomN(65536),0);
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
   townMeleeHit(target,damage);
#else
   hurtEnemy(target,damage*64);
#endif
   townWear(0);hits++;}
 }
}
static ROM_CODE int campaignNativeStrike(int i,int special);
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/combat.inc"
#include "campaign/raiders_ai.inc"
#endif
static void monsterStrike(Enemy*m){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(m->delayed==1&&counselor(m)){m->delayed=0;return;}
 if(campaignNativeStrike((int)(m-enemies),0))return;
#endif
 int playerDistance=distanceSq(m->x,m->z,px,pz);
 if(blockCasterTest&&m->type==SKELETON_CAPTAIN_TYPE&&playerHealth>0&&
    playerDistance>=CASTER_TEST_MIN*CASTER_TEST_MIN&&playerDistance<=CASTER_TEST_MAX*CASTER_TEST_MAX&&
    clearShot(m->x,m->z,px,pz)){
  enemyTestCast(m->x,m->z,px,pz,4);
  return;
 }
 int tx=px,tz=pz;magicEnemyDestination((int)(m-enemies),&tx,&tz);
 if(playerHealth<=0||distanceSq(m->x,m->z,tx,tz)>360*360||!clearShot(m->x,m->z,tx,tz))return;
 const MonsterType*t=&monsterTypes[m->type];
 /* Level-1 warrior: AC 10, dexterity 20. Original melee hit formula. */
 int chance=t->hit+2*(t->level-1)+30-townArmor()-townEffects.stats[2]/5;if(chance<15)chance=15;
 if((int)randomN(100)<chance){
  unsigned power=t->damageMin+randomN(t->damageMax-t->damageMin+1);
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(campaignDifficulty==1)power=2*(power+2);else if(campaignDifficulty==2)power=4*power+6;
#endif
  magicEnemyStrike((int)(m-enemies),power);
 }
}
static ROM_CODE int seekCorpse(int i){
 Enemy*m=&enemies[i];int best=4*256*4*256,target=-1;
 for(int j=0;j<MONSTER_COUNT;j++)if(enemies[j].corpse){
  int d=distanceSq(m->x,m->z,enemies[j].x,enemies[j].z);
  if(d<best){best=d;target=j;}
 }
 if(target<0)return 0;
 Enemy*c=&enemies[target];
 if(best<180*180){state(m,SPECIAL);return 1;}
 return startWalk(i,direction(c->x-m->x,c->z-m->z));
}
#ifdef CAMPAIGN_UNIQUES
#include "campaign/unique_packs.inc"
#else
#define campaignUniqueSpawn() ((void)0)
#endif
static ROM_CODE void decide(int i){
 Enemy*m=&enemies[i];const MonsterType*t=&monsterTypes[m->type];
 if(playerHealth<=0)return;
 int tx=px,tz=pz;magicEnemyDestination(i,&tx,&tz);
 int near=distanceSq(m->x,m->z,tx,tz)<300*300;
 if(m->wait){m->wait--;return;}
#ifdef CAMPAIGN_UNIQUES
 if(m->type>=MEMBER_FIRST&&followLeader(i))return;
#endif
 if(blockCasterTest&&m->type==SKELETON_CAPTAIN_TYPE){
  int d=distanceSq(m->x,m->z,px,pz);
  if(d>=CASTER_TEST_MIN*CASTER_TEST_MIN&&d<=CASTER_TEST_MAX*CASTER_TEST_MAX&&clearShot(m->x,m->z,px,pz)){
   m->heading=direction(px-m->x,pz-m->z);state(m,ATTACK);return;
  }
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(t->ai==CAMPAIGN_AI_SNEAK){campaignSneakDecision(i,tx,tz);return;}
 if(campaignSpitter(t->ai)||t->ai==CAMPAIGN_AI_STORM||t->ai==CAMPAIGN_AI_MEGA){campaignStormDecision(i,tx,tz);return;}
 if(m->type>=6&&(t->ai==CAMPAIGN_AI_CLEAVER||t->ai==CAMPAIGN_AI_BAT||
                t->ai==CAMPAIGN_AI_SNAKE||t->ai==CAMPAIGN_AI_ZOMBIE)){
  campaignRaiderDecision(i,tx,tz);return;
 }
 if(campaignGargoyleDecision(i,tx,tz)||campaignKingDecision(i,tx,tz)||campaignMeleeDecision(i,tx,tz)||campaignRhinoDecision(i,tx,tz)||campaignRangedDecision(i,tx,tz))return;
#endif
 if(t->ai==FALLEN&&m->fear){if(startWalk(i,m->heading))m->fear--;else m->fear=0;return;}
 if(t->ai==SCAVENGER){
  if(m->health<m->maxHealth/2&&!m->healTries)m->healTries=10;
  if(m->healTries){m->healTries--;if(seekCorpse(i))return;}
 }
 if(t->ai==FALLEN&&m->frame==t->anim[STAND].count-1&&randomN(4)==0){
  state(m,SPECIAL);m->health+=2;if(m->health>m->maxHealth)m->health=m->maxHealth;
  for(int j=0;j<MONSTER_COUNT;j++)if(enemies[j].health>0&&monsterTypes[enemies[j].type].ai==FALLEN&&distanceSq(m->x,m->z,enemies[j].x,enemies[j].z)<4*256*4*256)enemies[j].rally=105;
  return;
 }
 m->heading=direction(tx-m->x,tz-m->z);
 if(t->ai==ZOMBIE){
  if(randomN(100)>=10)return;
  if(near)state(m,ATTACK);else startWalk(i,m->heading);return;
 }
 if(m->delayed||(t->ai==FALLEN&&m->rally)||randomN(100)<(near?20u:65u)){
  m->delayed=0;if(near)state(m,ATTACK);else startWalk(i,m->heading);
 }else {m->wait=(near?10:15)+randomN(10);m->delayed=1;}
}
static ROM_CODE void campaignTickEnding(void);
static ROM_CODE int campaignDiabloWait(Enemy*);
static void monstersTick(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignTickEnding();campaignQuestRewards();campaignQuestStep();
#endif
 PROFILE_BEGIN(AI);
 logicTicks++;activeMonsters=0;
 for(int i=0;i<MONSTER_COUNT;i++){
  Enemy*m=&enemies[i];
  /* Archived or inactive zero-HP records cannot resume attacks or healing.
   * Real death animations still finish and settle through the usual path. */
  if(m->health<=0&&m->state!=DEATH)continue;
  if((m->health>0&&magicEnemyFrozen(i))||m->corpse||distanceSq(m->x,m->z,px,pz)>=AWARENESS_RADIUS_SQ)continue;
  activeMonsters++;if(m->flash)m->flash--;
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(campaignDiabloWait(m))continue;
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(m->state==SPECIAL){
   if(counselor(m)){counselFade(m);continue;}
   if(campaignSneak(m)){campaignSneakFade(m);continue;}
   if(m->rally&&monsterTypes[m->type].ai==CAMPAIGN_AI_MEGA){m->rally--;continue;}
  }
  if(campaignGargoyleTick(i))continue;
  if(campaignRhinoTick(i))continue;
  if(monsterTypes[m->type].ai==FALLEN&&m->rally)m->rally--;
#else
  if(m->rally)m->rally--;
#endif
  const MonsterType*t=&monsterTypes[m->type];const MonsterAnim*a=&t->anim[m->state];
  if(++m->clock>=a->rate){
   m->clock=0;m->frame++;
   if(m->state==WALK){
    int nx=m->fromX+divi((m->toX-m->fromX)*m->frame,a->count),nz=m->fromZ+divi((m->toZ-m->fromZ)*m->frame,a->count);
    /* The player may move after this step was reserved: recheck each pose. */
    if(!terrainPath(m->x,m->z,nx,nz,40)||(playerHealth>0&&distanceSq(nx,nz,px,pz)<150*150)){state(m,STAND);m->wait=0;continue;}
    m->x=nx;m->z=nz;
   }
   if(m->state==ATTACK&&m->frame+1==t->hitFrame)monsterStrike(m);
#if HW_FLOOR && CAMPAIGN_NATIVE
   if(m->state==SPECIAL&&(campaignSpitter(t->ai)||t->ai==CAMPAIGN_AI_STORM||t->ai==CAMPAIGN_AI_MEGA||t->ai==CAMPAIGN_AI_DIABLO)&&
      m->frame==campaignMonsterSpecialImpact[m->type]){
    campaignNativeStrike(i,1);
    if(t->ai==CAMPAIGN_AI_MEGA)m->rally=14;
   }
#endif
   if(m->frame>=a->count){
    if(m->state==DEATH){m->frame=a->count-1;settleCorpse(m);continue;}
    if(m->state==SPECIAL&&t->ai==SCAVENGER){m->health+=64;if(m->health>m->maxHealth)m->health=m->maxHealth;if(m->health>=m->maxHealth*3/4)m->healTries=0;}
    if(m->state==STAND)m->frame=0;else state(m,STAND);
   }
  }
  if(m->state==STAND){
#if HW_FLOOR && CAMPAIGN_NATIVE
   if(campaignDiabloWait(m))continue;
#endif
   decide(i);
  }
 }
 PROFILE_END(AI);
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/population.inc"
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
/* Build a floor-local loading plan from actual living actors, including fixed
 * bosses. One representative per kind, nearest to the entrance first. Keep
 * all decoded frames in the shared bounded cache; never evict during loading. */
static ROM_CODE void campaignWarmMonsters(void){
 campaignResetImages();
 u8 order[MONSTER_COUNT];unsigned count=0;
 for(unsigned i=0;i<MONSTER_COUNT;i++){
  if(enemies[i].health<=0)continue;
  unsigned j=0;for(;j<count;j++)if(enemies[order[j]].type==enemies[i].type)break;
  if(j<count){
   Enemy*old=&enemies[order[j]];
   if(distanceSq(enemies[i].x,enemies[i].z,px,pz)<distanceSq(old->x,old->z,px,pz))order[j]=i;
  }else order[count++]=i;
 }
 for(unsigned i=1;i<count;i++){
  u8 at=order[i];unsigned j=i;Enemy*m=&enemies[at];
  while(j&&distanceSq(m->x,m->z,px,pz)<distanceSq(enemies[order[j-1]].x,enemies[order[j-1]].z,px,pz)){order[j]=order[j-1];j--;}
  order[j]=at;
 }
 /* Round zero prepares current poses. Later rounds prioritize attack impact, hit and walk poses facing
  * the arrival position, sharing source frames across variants.
  * Loading cannot make the entire floor animation bank fit in EWRAM. */
 for(unsigned step=0;step<64;step++){
  unsigned pending=0;
  for(unsigned i=0;i<count;i++){
   const Enemy*m=&enemies[order[i]];
   unsigned action=step?((step-1)%3==0?ATTACK:(step-1)%3==1?HIT:WALK):m->state;
   const MonsterAnim*a=&monsterTypes[m->type].anim[action];
   unsigned pose=step?(step-1)/3:m->frame;
   if(!a->count||(step&&pose>=a->count))continue;pending=1;
   if(step&&action==ATTACK)pose=(pose+monsterTypes[m->type].hitFrame-1)%a->count;
   unsigned facing=step?direction(px-m->x,pz-m->z):m->heading;
   unsigned dir=(4+((facing-yaw+16)&255)/32)&7;
   const MonsterFrame*f=&monsterFrames[a->first+dir*a->count+pose];
   /* Large strip poses are warmed on demand after projection, never in full. */
   if(!campaignFrameBytes[f-monsterFrames])continue;
   const u8*source=monsterPixels+f->offset;unsigned present=0;
   if((campaignFrameBytes[f-monsterFrames]&32768)&&source[0]==32)continue;
   for(unsigned j=0;j<CAMPAIGN_CACHE_ENTRIES;j++)if(campaignImages[j].source==source&&!campaignImages[j].tag){present=1;break;}
   if(present||campaignImageCursor+((((f->w*f->h+1)&~1u)+2*f->h+3)&~3u)>CAMPAIGN_CACHE_BYTES||campaignCacheWarm>=CAMPAIGN_CACHE_ENTRIES)continue;
   monsterRawImage(f);campaignCacheWarm++;
  }
  if(!pending)break;
 }
}
#endif
static ROM_CODE void initMonsters(void){
 floorCached=0;corpseFloorDirty=0;
 rng=20261205^dungeonSeed;logicTicks=logicRemainder=0;kills=0;playerHealth=PLAYER_MAX_HP;
 /* Clear all slots first so reset placement cannot depend on old occupants. */
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){0};
 #if HW_FLOOR && CAMPAIGN_NATIVE
 campaignEndingTicks=0;
 if(inTown){for(int i=0;i<MONSTER_COUNT;i++)enemies[i].corpse=1;return;}
 if(dungeonFloorNumber==16){campaignWaterPopulation();return;}
 if(dungeonFloorNumber==19){campaignVilePopulation();return;}
 if(dungeonFloorNumber==18){campaignKingPopulation();return;}
 if(dungeonFloorNumber==17){campaignBonePopulation();return;}
 if(dungeonFloorNumber==15){campaignFinalPopulation();campaignUniqueSpawn();return;}
 u8 roster[6];unsigned count=campaignRoster(roster);if(!count)return;
#endif
 for(int i=0;i<MONSTER_COUNT;i++){
  Enemy*m=&enemies[i];*m=(Enemy){0};
#if HW_FLOOR && CAMPAIGN_NATIVE
  m->type=roster[i%count];
#else
  m->type=i%6;
#endif
  const MonsterType*t=&monsterTypes[m->type];
  #if HW_FLOOR && CAMPAIGN_NATIVE
  m->health=m->maxHealth=campaignHP(m->type);
#else
  m->health=m->maxHealth=(t->hpMin+randomN(t->hpMax-t->hpMin+1))*32;
  if(m->health<64)m->health=m->maxHealth=64;
  m->health=m->maxHealth=m->health*(6+campaignDifficulty*3+dungeonFloorNumber)/2;

#endif
  int cell,attempts=0;
  do {if(++attempts>20000){m->health=0;m->corpse=0;break;}cell=randomN(6400);m->x=(cell%80)*256+128;m->z=(cell/80)*256+128;}
  while(!dungeonCells[cell]||questReserved(cell%80,cell/80)||distanceSq(m->x,m->z,px,pz)<START_SAFE_RADIUS*START_SAFE_RADIUS||propBlocks(m->x,m->z,40)||occupied(m->x,m->z,i));
  m->heading=128;m->frame=randomN(t->anim[STAND].count);m->wait=20;
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
 questActors();campaignUniqueSpawn();
#endif
 /* No showcase cluster: every enemy keeps its normal floor placement. */
}
