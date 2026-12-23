/* Deterministic checks for the real catalog and shared 20 Hz charge logic.
 * Only navigation, the RNG, and lightning/impact sinks are stand-ins. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
#define ROM_CODE
#define MONSTER_COUNT 3
enum { STAND,WALK,ATTACK,HIT,DEATH,SPECIAL,MELEE_RANGE_SQ=360*360 };
#include "../../campaign/monster_assets.h"
#include "../../campaign/monster_roster.h"
typedef struct {
 int x,z,fromX,fromZ,toX,toZ;
 short health,maxHealth;
 u8 type,state,frame,clock,heading,wait,delayed,fear,rally,healTries,corpse,flash;
} Enemy;
static Enemy enemies[MONSTER_COUNT];
static unsigned rolls[32],cursor,blocked,prop,lightning,impacts;
static int px,pz,playerHealth=70;
static int absi(int x){return abs(x);}
static int divi(int a,int b){return a/b;}
static unsigned randomN(unsigned n){assert(cursor<32);return rolls[cursor++]%n;}
static int distanceSq(int x,int z,int a,int b){return (x-a)*(x-a)+(z-b)*(z-b);}
static int direction(int x,int z){return x?(x>0?64:192):(z>=0?0:128);}
static int clearShot(int a,int b,int c,int d){return !blocked;}
static int terrainPath(int a,int b,int c,int d,int r){return !blocked;}
static int propBlocks(int x,int z,int r){return prop;}
static int magicEnemyDestination(int i,int*x,int*z){return 0;}
static int startWalk(int i,int dir){
 if(blocked)return 0;
 enemies[i].heading=dir;enemies[i].state=WALK;return 1;
}
static int campaignWalkExact(int i,int dir){return startWalk(i,dir);}
static int campaignRoundWalk(int i,int dir){return startWalk(i,dir);}
static void state(Enemy*m,int s){m->state=s;m->frame=m->clock=0;}
static void campaignRhinoImpact(int i){impacts++;}
static void campaignFamiliarLightning(int i,int x,int z){
 assert(enemies[i].type==CAMPAIGN_MONSTER_FAMILIAR&&x==px&&z==pz);
 lightning++;
}
#include "../../campaign/rhino_ai.inc"
#include "../../campaign/raiders_ai.inc"
#include "../../campaign/sneak_ai.inc"
static int campaignCanStep(int i,int dir){return !blocked;}
#include "../../campaign/storm_ai.inc"

static Enemy* reset(unsigned kind,int tiles){
 memset(enemies,0,sizeof enemies);
 memset(rolls,0,sizeof rolls);
 blocked=prop=cursor=impacts=lightning=0;
 enemies[0]=(Enemy){.type=kind,.x=4096,.z=4096,.health=6400,.maxHealth=6400};
 px=4096;pz=4096+tiles*256;
 return enemies;
}
static void think(void){campaignRaiderDecision(0,px,pz);}
static void verifyCharge(unsigned kind,int distance){
 Enemy*m=reset(kind,distance);
 think();
 assert(m->fear==3&&m->fromX==0&&m->fromZ==32768&&m->z==4224);
 for(unsigned tick=0;tick<20&&m->fear==3;tick++)assert(campaignRhinoTick(0));
 assert(!m->fear&&m->state==HIT&&m->delayed==2&&m->z==pz-256&&!impacts);
 state(m,STAND);think();
 assert(m->state==ATTACK);
 reset(kind,distance);think();blocked=1;
 assert(campaignRhinoTick(0)&&!m->fear&&!impacts&&m->z==4224);
 reset(kind,distance);prop=1;think();assert(!m->fear);
 reset(kind,distance);enemies[1]=(Enemy){.x=4096,.z=4352,.health=800};
 think();assert(!m->fear);
 reset(kind,distance);think();state(m,HIT);assert(!campaignRhinoTick(0)&&!m->fear&&!m->rally);
}
static void verifySneak(unsigned kind){
 Enemy*m=reset(kind,1);
 assert(campaignHidden(m)&&campaignNoStone(m)&&!campaignNoMissile(m));
 blocked=1;campaignSneakDecision(0,px,pz);assert(m->state==STAND);
 blocked=0;campaignSneakDecision(0,px,pz);
 assert(m->state==SPECIAL&&m->rally==SNEAK_APPEARING&&campaignNoStone(m));
 for(unsigned t=0;t<15;t++){assert(m->frame==t&&!campaignHidden(m));campaignSneakFade(m);}
 assert(m->rally==SNEAK_VISIBLE&&m->state==STAND&&!campaignNoStone(m));
 campaignSneakDecision(0,px,pz);assert(m->state==ATTACK);
 state(m,HIT);campaignSneakReveal(m);assert(m->fear==1);
 for(unsigned attempt=1;attempt<=9;attempt++){
  assert(campaignNoMissile(m)==(kind==CAMPAIGN_MONSTER_ILLUSION_WEAVER));
  state(m,STAND);campaignSneakDecision(0,px,pz);
  assert(m->state==WALK&&m->fear==attempt+1);
 }
 state(m,STAND);campaignSneakDecision(0,px,pz);
 assert(m->state==ATTACK&&!m->fear&&!campaignNoMissile(m));
 state(m,STAND);pz=m->z+(6-campaignMonsterIntelligence[kind])*256;
 campaignSneakDecision(0,px,pz);
 assert(m->state==SPECIAL&&m->rally==SNEAK_VANISHING);
 for(unsigned t=0;t<15;t++){assert(m->frame==14-t&&!campaignHidden(m));campaignSneakFade(m);}
 assert(campaignHidden(m)&&m->state==STAND);
 pz=m->z+256;campaignSneakDecision(0,px,pz);
 assert(!campaignHidden(m)&&m->state==SPECIAL);
 state(m,HIT);campaignSneakReveal(m);
 assert(!campaignHidden(m)&&!campaignNoStone(m));
}
static void verifyStorm(unsigned kind){
 Enemy*m=reset(kind,2);
 int flame=monsterTypes[kind].ai==CAMPAIGN_AI_MEGA;
 assert(campaignMonsterSpecialImpact[kind]==(flame?3:8));
 blocked=1;campaignStormDecision(0,px,pz);assert(m->state==STAND);
 blocked=0;campaignStormDecision(0,px,pz);assert(m->state==SPECIAL);
 reset(kind,1);rolls[0]=2500;rolls[1]=1;campaignStormDecision(0,px,pz);
 assert(m->state==ATTACK);
 reset(kind,4);rolls[0]=9000;campaignStormDecision(0,px,pz);
 assert(m->state==WALK&&m->healTries==1&&m->fear);
}
int main(void){
 Enemy*m=reset(CAMPAIGN_MONSTER_THE_BUTCHER,3);
 blocked=1;think();assert(m->state==STAND);
 blocked=0;think();assert(m->state==WALK&&!cursor);
 pz=m->z+256;state(m,STAND);think();assert(m->state==ATTACK&&!cursor);
 puts("PASS Butcher respects closed sight, then pursues and attacks without the generic delay");
 for(unsigned k=CAMPAIGN_MONSTER_ZOMBIE;k<=CAMPAIGN_MONSTER_BLACK_DEATH;k++){
  reset(k,1);unsigned chance=10+2*campaignMonsterIntelligence[k];
  rolls[0]=chance;think();assert(m->state==STAND);
  rolls[1]=chance-1;think();assert(m->state==ATTACK);
  reset(k,4+2*campaignMonsterIntelligence[k]);m->heading=128;rolls[1]=99;think();
  assert(m->state==WALK&&m->heading==128);
  reset(k,4+2*campaignMonsterIntelligence[k]);m->heading=128;rolls[2]=3;think();
  assert(m->state==WALK&&m->heading==96);
 }
 puts("PASS zombie family intelligence, idle thresholds and long-range wandering");
 for(unsigned k=CAMPAIGN_MONSTER_FIEND;k<=CAMPAIGN_MONSTER_FAMILIAR;k++){
  reset(k,1);blocked=1;think();assert(!lightning&&m->state==STAND);
  blocked=0;think();assert(m->state==ATTACK&&m->fear==1);
  state(m,STAND);think();assert(m->state==WALK&&m->heading==128&&m->fear==2);
  state(m,STAND);think();assert(m->state==WALK&&m->heading==224&&!m->fear);
  assert(lightning==(k==CAMPAIGN_MONSTER_FAMILIAR));
  reset(k,4);m->rally=20;think();assert(m->state==STAND);
  think();assert(m->state==WALK&&m->delayed);
 }
 verifyCharge(CAMPAIGN_MONSTER_GLOOM,6);
 puts("PASS four bats, backstep and flank, Familiar lightning, Gloom charge");
 for(unsigned k=CAMPAIGN_MONSTER_CAVE_VIPER;k<=CAMPAIGN_MONSTER_AZURE_DRAKE;k++){
  reset(k,5);
  static const unsigned expected[6]={32,32,0,224,224,0};
  for(unsigned step=0;step<6;step++){
   rolls[step]=99;state(m,STAND);think();
   assert(m->state==WALK&&m->heading==expected[step]);
  }
  assert(!m->healTries);
  reset(k,5);think();assert(m->state==STAND&&m->delayed==1);think();assert(m->state==WALK&&!m->delayed);
  reset(k,2);m->delayed=2;rolls[0]=99;think();assert(!m->fear);
  verifyCharge(k,2);
 }
 reset(CAMPAIGN_MONSTER_FALLEN_ONE_4,3);m->fear=3;
 assert(!campaignRhinoTick(0)&&m->fear==3);
 for(unsigned k=34;k<=37;k++)verifySneak(k);
 puts("PASS all Hidden fades, stoning gate, bounded retreat, Illusion Weaver missile gate and reappearance");
 for(unsigned k=68;k<=71;k++)verifyStorm(k);
 for(unsigned k=76;k<=79;k++)verifyStorm(k);
 puts("PASS eight ranged variants, sight, native cast impacts, melee and circle decisions");
 puts("PASS four vipers, six-step weave, delayed retry, no chain charge, charge interception and no borrowed Rhino knockback");
 return 0;
}
