/* GBA spell IDs, damage/cost rules and effect lifetimes, adapted to continuous
 * shoulder-view coordinates. Source: reference/gba-all-spells. Simulation is
 * fixed at 20 Hz; rendering/admission never changes damage or lifetime. */
#include "magic_defs.h"
#define MAGIC_BOLTS 16
#define MAGIC_EFFECTS 16
#define MAGIC_NOVAS 4
#define MAGIC_NOVA_STEP 128
#define MAGIC_NOVA_TICKS (8*256/MAGIC_NOVA_STEP)
#define MAGIC_FLASH_TICKS 29
#define GUARDIAN_SUMMON_TICKS 15
#define GUARDIAN_FADE_TICKS 14
#define GUARDIAN_FIRE_INTERVAL 16
#define GUARDIAN_MIN_TICKS 96
typedef struct {int x,z,previousX,previousZ;int trailX[2],trailZ[2];short vx,vz;u16 ticks,age,power;short lastCell; signed char target;u8 spell,level,heading,owner;} MagicBolt;
typedef struct {short x,z,hp;u16 ticks,age,power; signed char target;u8 spell,level,delay,heading,action;} MagicEffect;
typedef struct {short x,z;u16 power;u8 age,hit[(MONSTER_COUNT+7)/8];} MagicNova;
/* Support recipients are world actors, never the caster. Empty in solo play. */
typedef struct {short x,z,hp,maxHp,mana;u8 active;} MagicAlly;
static MagicBolt magicBolts[MAGIC_BOLTS];
static MagicEffect magicEffects[MAGIC_EFFECTS];
static MagicNova magicNovas[MAGIC_NOVAS];
static MagicAlly magicAllies[3];
static u16 stoneTicks[MONSTER_COUNT];
static u8 apocalypsePending[(MONSTER_COUNT+7)/8];
static short apocalypseX[MONSTER_COUNT],apocalypseZ[MONSTER_COUNT];
static int magicSelected,magicLevel,magicHeroLevel,magicStat,magicMana,magicShield,magicInfra;
static int magicMenu,magicCasting,magicCastId,magicCastLevel,magicMessage;
static int magicCastX,magicCastZ,magicCastHeading,magicCastClass;
static unsigned magicCasts,magicFailures,magicTicks,magicRemainder;
static int magicPortalX,magicPortalZ,magicPortal;
/* A destination callback must supply a real town. No dungeon-start substitute. */
static int (*magicTownTransition)(int returnX,int returnZ);
static unsigned magicScale(unsigned d,unsigned n){while(n--)d+=d>>3;return d>65535?65535:d;}
#include "magic_damage.inc"
static ROM_CODE int magicCost(int s,int level,int cls){
 if(s<1||s>SPELL_MAX||!spell_defs[s].name)return 0;
 const SpellDef*d=&spell_defs[s];int adj=(level?level-1:0)*d->adjust;
 if(s==SPELL_FIREBOLT)adj/=2;if(s==SPELL_RESURRECT)adj=(level?level-1:0)*2;
 int cost=d->mana-adj;if(s==SPELL_HEAL||s==SPELL_HEAL_OTHER)cost+=2*magicHeroLevel;
 cost*=64;if(cls==1)cost-=cost/4;return cost<d->minimum*64?d->minimum*64:cost;
}
static ROM_CODE unsigned magicHeal(int level,int cls){
 unsigned n=randomN(10)+1;for(int i=0;i<magicHeroLevel;i++)n+=randomN(4)+1;
 for(int i=0;i<level;i++)n+=randomN(6)+1;return cls==0?n*2:cls==1?n+n/2:n;
}
static ROM_CODE int magicTarget(int x,int z,int radius,int cone){
 int best=-1,dist=radius*radius;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0){
  int dx=enemies[i].x-x,dz=enemies[i].z-z,d=dx*dx+dz*dz;
  if(d>=dist)continue;
  if(cone){
   int f=(dx*sine[heading]+dz*sine[(heading+64)&255])>>8,side=(dx*sine[(heading+64)&255]-dz*sine[heading])>>8;
   if(f<=0||absi(side)>f||!playerCanTarget(i,d))continue;
  }else if(campaignQuestProtected(i)||campaignHidden(&enemies[i])
#if HW_FLOOR && CAMPAIGN_NATIVE
   ||counselRelocating(&enemies[i])
#endif
   ||!clearShot(x,z,enemies[i].x,enemies[i].z))continue;
  best=i;dist=d;
 }return best;
}
static ROM_CODE int magicFree(int x,int z){
 if(!canStand(x,z))return 0;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0&&distanceSq(x,z,enemies[i].x,enemies[i].z)<150*150)return 0;
 for(int i=0;i<MAGIC_EFFECTS;i++)if(magicEffects[i].spell==SPELL_GOLEM&&distanceSq(x,z,magicEffects[i].x,magicEffects[i].z)<150*150)return 0;
 return 1;
}
static ROM_CODE int magicNear(int*x,int*z,int radius,int los){
 int ox=(*x&~255)+128,oz=(*z&~255)+128;
 for(int r=0;r<=radius;r++)for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
  int xx=ox+dx*256,zz=oz+dz*256;
  if(magicFree(xx,zz)&&(!los||clearShot(px,pz,xx,zz))){*x=xx;*z=zz;return 1;}
 }return 0;
}
static ROM_CODE int magicAllyTarget(int dead){
 int target=-1,best=8*256*8*256;
 for(int i=0;i<3;i++){MagicAlly*a=&magicAllies[i];int d=distanceSq(px,pz,a->x,a->z);
  if(a->active&&((a->hp<=0)==dead)&&d<best&&clearShot(px,pz,a->x,a->z)){target=i;best=d;}}
 return target;
}
static ROM_CODE void magicHit(int i,unsigned power,int s){
 if(i<0||i>=MONSTER_COUNT||enemies[i].health<=0||campaignQuestProtected(i))return;
 if(s!=SPELL_GOLEM&&campaignNoMissile(&enemies[i]))return;
 int ai=monsterTypes[enemies[i].type].ai,undead=ai==ZOMBIE||ai==SKELETON;
#if HW_FLOOR && CAMPAIGN_NATIVE
 unsigned kind=enemies[i].type;
 if(kind>=6){
  undead=campaignMonsterUndead[kind];unsigned element=spell_defs[s].element;
  unsigned resist=campaignDifficulty==2?campaignMonsterHellResist[kind]:campaignMonsterResist[kind];
  if(s!=SPELL_HOLY&&element){if(resist&(1u<<(element-1)))return;if(resist&(8u<<(element-1)))power/=4;}
 }
#endif
 if(s==SPELL_HOLY&&!undead)return;
 /* All Cathedral undead in this roster have native IMMUNE_MAGIC. Holy Bolt
  * bypasses that resistance; Apocalypse and Golem are physical in GBA rules. */
 if(s!=SPELL_HOLY&&spell_defs[s].element==1&&undead
#if HW_FLOOR && CAMPAIGN_NATIVE
    &&enemies[i].type<6
#endif
 )return;
 if(power>511)power=511;hurtEnemy(i,(int)power*64);hits++;
}
static ROM_CODE int magicHitRoll(int i){int chance=magicStat-2*monsterTypes[enemies[i].type].level+50+(playerClass==2?20:0);if(chance<5)chance=5;if(chance>95)chance=95;return stoneTicks[i]||randomN(100)<(unsigned)chance;}
static ROM_CODE void magicBlast(int x,int z,int power,int s,int radius,int roll){
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0&&absi((enemies[i].x>>8)-(x>>8))<=radius&&absi((enemies[i].z>>8)-(z>>8))<=radius&&clearShot(x,z,enemies[i].x,enemies[i].z)&&(!roll||magicHitRoll(i)))magicHit(i,power,s);
}
static ROM_CODE int magicEffect(int s,int level,int power,int x,int z,int ticks){
 int slot=-1;for(int i=0;i<MAGIC_EFFECTS;i++)if(!magicEffects[i].spell){slot=i;break;}
 if(slot<0)return -1;
 magicEffects[slot]=(MagicEffect){.x=x,.z=z,.ticks=ticks,.power=power,.target=-1,.spell=s,.level=level,.heading=heading};return slot;
}
static int magicTrailBolt(int spell){
 return spell==SPELL_LIGHTNING||spell==SPELL_CHAIN||spell==SPELL_CHARGED;
}
static ROM_CODE MagicBolt *spawnMagicBolt(int s,int level,int power,int x,int z,int tx,int tz,int ticks){
 int i;for(i=0;i<MAGIC_BOLTS&&magicBolts[i].spell;i++){}if(i==MAGIC_BOLTS)return 0;
 int dx=tx-x,dz=tz-z;if(!dx&&!dz){dx=sine[heading];dz=sine[(heading+64)&255];}
 unsigned len=root(dx*dx+dz*dz);if(!len)return 0;
 /* Orthogonal world equivalent of the original native isometric speed.
  * Camera rotation never changes simulation velocity. */
 int fastLightning=s==SPELL_LIGHTNING||s==SPELL_CHAIN;
 int speed=s==SPELL_FIREBOLT?8+level:s==SPELL_CHARGED?8:fastLightning?32:16;
 if(speed>40)speed=40;
 speed=(speed*181/16)*(fastLightning?5:7)/8;
 magicBolts[i]=(MagicBolt){.x=x*256,.z=z*256,.previousX=x*256,.previousZ=z*256,.trailX={x*256,x*256},.trailZ={z*256,z*256},.vx=divi(dx*speed,len),.vz=divi(dz*speed,len),.ticks=ticks,.power=power,.lastCell=(z>>8)*80+(x>>8),.target=-1,.spell=s,.level=level,.heading=angle256(dx,dz)};
 return &magicBolts[i];
}
static int magicBolt(int s,int level,int power,int x,int z,int tx,int tz,int ticks){
 return spawnMagicBolt(s,level,power,x,z,tx,tz,ticks)!=0;
}
static int enemyTestCast(int x,int z,int targetX,int targetZ,int damage){
 MagicBolt *bolt=spawnMagicBolt(SPELL_FIREBOLT,1,damage,x,z,targetX,targetZ,40);
 if(!bolt)return 0;
 bolt->owner=1;
 return 1;
}
static ROM_CODE int magicTelekinesis(int tx,int tz){
 int best=-1,dist=8*256*8*256;
 for(int z=(pz>>8)-8;z<=(pz>>8)+8;z++)for(int x=(px>>8)-8;x<=(px>>8)+8;x++){
  if((unsigned)x>=80||(unsigned)z>=80||dungeonCells[z*80+x]!=2)continue;
  int xx=x*256+128,zz=z*256+128,d=distanceSq(px,pz,xx,zz);
  int beforeX=xx-(xx>px?256:xx<px?-256:0),beforeZ=zz-(zz>pz?256:zz<pz?-256:0);
  if(d<dist&&clearShot(px,pz,beforeX,beforeZ)){dist=d;best=z*80+x;}
 }
 if(best>=0)return tryDoorToggle(best);
 int t=magicTarget(px,pz,8*256,1);if(t<0)return 0;
 Enemy*m=&enemies[t];int dx=(m->x>px)-(m->x<px),dz=(m->z>pz)-(m->z<pz);
 int x=m->x+dx*256,z=m->z+dz*256;if(!magicFree(x,z)||!terrainPath(m->x,m->z,x,z,40))return 0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(campaignSneak(m))campaignSneakReveal(m);
#endif
 m->x=x;m->z=z;state(m,HIT);return 1;
}
static ROM_CODE int magicApply(int s,int level){
 int target=magicTarget(px,pz,VISIBILITY_RADIUS,1);
 int tx=target<0?px+sine[heading]*6:enemies[target].x,tz=target<0?pz+sine[(heading+64)&255]*6:enemies[target].z;
 unsigned power=magicDamage(s,level);
 switch(s){
 case SPELL_HEAL:playerHealth+=magicHeal(level,playerClass);if(playerHealth>PLAYER_MAX_HP)playerHealth=PLAYER_MAX_HP;return 1;
 case SPELL_INFRA:{unsigned ticks=1584;for(int i=0;i<level;i++)ticks+=ticks>>3;magicInfra=ticks;return 1;}
 case SPELL_SHIELD:magicShield=level?2:1;return 1;
 case SPELL_HEAL_OTHER:case SPELL_RESURRECT:{
  int t=magicAllyTarget(s==SPELL_RESURRECT);if(t<0)return 0;MagicAlly*a=&magicAllies[t];
  if(s==SPELL_RESURRECT){int x=a->x,z=a->z;if(!magicNear(&x,&z,3,0)||distanceSq(x,z,px,pz)<150*150)return 0;a->x=x;a->z=z;a->hp=10;a->mana=0;magicEffect(s,0,0,x,z,16);}
  else a->hp+=magicHeal(level,playerClass);if(a->hp>a->maxHp)a->hp=a->maxHp;return 1;
 }
 case SPELL_TOWN:{if(!magicTownTransition)return 0;int x=px+sine[heading],z=pz+sine[(heading+64)&255];if(!magicNear(&x,&z,2,0)||!magicTownTransition(x,z))return 0;magicPortalX=x;magicPortalZ=z;magicPortal=1;return 1;}
 case SPELL_PHASING:case SPELL_TELEPORT:{
  if(s==SPELL_PHASING){int found=0;for(int n=0;n<64;n++){tx=(px&~255)+128+((int)randomN(13)-6)*256;tz=(pz&~255)+128+((int)randomN(13)-6)*256;if(distanceSq(tx,tz,px,pz)>=128*128&&magicFree(tx,tz)){found=1;break;}}if(!found)return 0;}
  else {tx=px+sine[heading]*6;tz=pz+sine[(heading+64)&255]*6;if(!magicNear(&tx,&tz,5,0))return 0;}
  if(tx==px&&tz==pz)return 0;px=tx;pz=tz;fx=px*256;fz=pz*256;floorCached=0;return 1;
 }
 case SPELL_TELEKINESIS:return magicTelekinesis(tx,tz);
 case SPELL_STONE:if(target<0||campaignNoStone(&enemies[target]))return 0;stoneTicks[target]=(level+6<15?level+6:15)*16;state(&enemies[target],STAND);return 1;
 case SPELL_APOCALYPSE:
  for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0){int dx=(enemies[i].x>>8)-(px>>8),dz=(enemies[i].z>>8)-(pz>>8);
   if(dx>=-8&&dx<8&&dz>=-8&&dz<8&&!campaignQuestProtected(i)&&canStand(enemies[i].x,enemies[i].z)){apocalypsePending[i>>3]|=1<<(i&7);apocalypseX[i]=enemies[i].x;apocalypseZ[i]=enemies[i].z;magicHit(i,power,s);}}
  return 1;
 case SPELL_FLASH:if(magicEffect(s,level,0,px,pz,MAGIC_FLASH_TICKS)<0)return 0;magicBlast(px,pz,power,s,1,0);return 1;
 case SPELL_GOLEM:{if(!magicNear(&tx,&tz,2,1))return 0;int slot=-1;
  for(int i=0;i<MAGIC_EFFECTS;i++)if(magicEffects[i].spell==s){slot=i;break;}
  if(slot<0)slot=magicEffect(s,level,2*(level+4),tx,tz,65535);if(slot<0)return 0;
  magicEffects[slot]=(MagicEffect){.x=tx,.z=tz,.hp=10*level+300*2/3,.ticks=65535,.power=2*(level+4),.target=-1,.spell=s,.level=level};return 1;
 }
 case SPELL_GUARDIAN:{
  if(target<0){tx=px+sine[heading]*3;tz=pz+sine[(heading+64)&255]*3;}
  if(!magicNear(&tx,&tz,5,1)||distanceSq(tx,tz,px,pz)<128*128)return 0;
  int ticks=(level+(magicHeroLevel>>1))*16;if(ticks<GUARDIAN_MIN_TICKS)ticks=GUARDIAN_MIN_TICKS;if(ticks>480)ticks=480;
  return magicEffect(s,level,power,tx,tz,ticks)>=0;
 }
 case SPELL_NOVA:for(int i=0;i<MAGIC_NOVAS;i++)if(!magicNovas[i].age){magicNovas[i]=(MagicNova){.x=px,.z=pz,.power=power,.age=1};return 1;}return 0;
 case SPELL_FIREWALL:case SPELL_INFERNO:{
  if(s==SPELL_FIREWALL){if(target<0){tx=px+sine[heading]*3;tz=pz+sine[(heading+64)&255]*3;}if(!magicNear(&tx,&tz,5,1))return 0;}
  else {tx=px+sine[heading];tz=pz+sine[(heading+64)&255];}
  int count=0;
  for(int n=0;n<5;n++){int k=n?((n+1)/2)*(n&1?1:-1):0;
   int x=tx+(s==SPELL_FIREWALL?sine[(heading+64)&255]*k:sine[heading]*n),z=tz+(s==SPELL_FIREWALL?-sine[heading]*k:sine[(heading+64)&255]*n);
   if(!canStand(x,z)||!clearShot(tx,tz,x,z)){if(s==SPELL_INFERNO)break;continue;}
   if(magicEffect(s,level,power,x,z,s==SPELL_FIREWALL?(10+level)*16:20+n*5)<0)break;count++;
  }return count!=0;
 }
 case SPELL_CHAIN:{
  int n=0;
  for(int i=0;i<MONSTER_COUNT&&n<8;i++){
   const Enemy*m=&enemies[i];
   if(m->health>0&&playerCanTarget(i,distanceSq(px,pz,m->x,m->z)))
    n+=magicBolt(s,level,power,px,pz,m->x,m->z,50);
  }
  return n!=0;
 }
 case SPELL_WAVE:{int side=level/2+2;if(side>7)side=7;int n=0;
  for(int index=0;index<=side*2;index++){int k=index?((index+1)/2)*(index&1?1:-1):0;int x=px+sine[heading]+sine[(heading+64)&255]*k,z=pz+sine[(heading+64)&255]-sine[heading]*k;
   if(magicFree(x,z)&&clearShot(px+sine[heading],pz+sine[(heading+64)&255],x,z))n+=magicBolt(s,level,power,x,z,x+sine[heading]*8,z+sine[(heading+64)&255]*8,64);}return n!=0;}
 case SPELL_CHARGED:{int n=4+level/2;if(n>MAGIC_BOLTS)n=MAGIC_BOLTS;int count=0;
  for(int i=0;i<n;i++){int d=(heading+(i-n/2)*32)&255;count+=magicBolt(s,level,power,px,pz,px+sine[d]*8,pz+sine[(d+64)&255]*8,64);}return count!=0;}
 default:return magicBolt(s,level,power,px,pz,tx,tz,100);
 }
}
/* The campaign shares earned books across class switches. The Sorcerer's
 * starting Firebolt is innate and must not unlock it for the other classes. */
static ROM_CODE int magicSupported(unsigned s){
 return s>0&&s<=SPELL_MAX&&spell_defs[s].name!=0;
}
static ROM_CODE unsigned magicBookLevel(unsigned s){
 if(!magicSupported(s))return 0;
 unsigned learned=townBookLevels[s];
 if(s==SPELL_FIREBOLT&&playerClass==2&&learned<2)return 2;
 return learned>15?15:learned;
}
static ROM_CODE unsigned magicBookRequirement(unsigned s){
 if(!magicSupported(s))return 255;
 unsigned req=spell_defs[s].magic,level=magicBookLevel(s);
 for(unsigned i=0;i<level;i++){req+=req/5;if(req>255)return 255;}
 return req;
}
/* Gear modifies power, including scrolls and charges, never what was learned. */
static ROM_CODE int magicEffectiveLevel(unsigned s){
 if(!magicSupported(s))return 0;
 int level=(int)magicBookLevel(s)+townEffects.spell_bonus;
 return level<0?0:level>255?255:level;
}
static ROM_CODE int magicCastRestriction(unsigned s){
 if(!magicSupported(s))return 10;
 if(inTown&&!spell_defs[s].town)return 2;
 if(s==SPELL_TOWN&&!magicTownTransition)return 2;
 if((s==SPELL_RESURRECT||s==SPELL_HEAL_OTHER)&&magicAllyTarget(s==SPELL_RESURRECT)<0)return 3;
 return 0;
}
static ROM_CODE int magicUnavailable(unsigned s){
 if(!magicBookLevel(s))return 10;
 if(!magicEffectiveLevel(s)||(townEffects.special_flags&ITEM_NOMANA))return 11;
 return magicCastRestriction(s);
}
static int magicLifeCost(unsigned s){return s==SPELL_BLOOD_STAR?5:s==SPELL_BONE_SPIRIT?6:0;}
static ROM_CODE int magicCanPay(unsigned s,int mana){
 int life=magicLifeCost(s);
 return playerHealth>(magicShield?0:life)&&magicMana>=mana+(magicShield?life*64:0);
}
static ROM_CODE void magicStartCast(int s,int level){
 if(!spell_defs[s].town){int target=magicTarget(px,pz,VISIBILITY_RADIUS,1);if(target>=0)heading=angle256(enemies[target].x-px,enemies[target].z-pz);}
 magicMessage=0;magicCasting=1;magicCastId=s;magicCastLevel=level;magicCastClass=playerClass;
 magicCastX=px;magicCastZ=pz;magicCastHeading=heading;attackActive=1;attackTime=attackHit=0;
}
static ROM_CODE int magicBegin(void){
 if(attackActive||campaignRecoveryTicks||(unsigned)magicSelected>=SHIELD_LOADOUT_SLOT)return 0;
 townPendingSlot=0;
 int s=magicList[magicSelected];
 magicMessage=magicUnavailable(s);if(magicMessage)return 0;
 int effective=magicEffectiveLevel(s);
 if(!magicCanPay(s,magicCost(s,effective,playerClass))){magicMessage=1;return 0;}
 magicStartCast(s,effective);return 1;
}
static ROM_CODE void magicRelease(void){
 int s=magicCastId,level=magicCastLevel,fromItem=townPendingSlot!=0;
 magicMessage=fromItem?magicCastRestriction(s):magicUnavailable(s);
 if(magicMessage||magicCastClass!=playerClass||(fromItem&&!townCastValid())){
  townPendingSlot=0;magicFailures++;return;
 }
 int cost=fromItem?0:magicCost(s,level,magicCastClass);
 if(!magicCanPay(s,cost)){townPendingSlot=0;magicFailures++;magicMessage=1;return;}
 int oldMana=magicMana,oldHp=playerHealth;
 magicMana-=cost;if(magicShield)magicMana-=magicLifeCost(s)*64;else playerHealth-=magicLifeCost(s);
 if(magicApply(s,level)){
  if(fromItem)townCastCommit();magicCasts++;magicMessage=0;
  audioPlay(cost>=20*64?AUDIO_SPELL_HEAVY:AUDIO_SPELL,AUDIO_COMBAT);
 }
 else{townPendingSlot=0;magicMana=oldMana;playerHealth=oldHp;magicFailures++;magicMessage=4;}
}
static ROM_CODE int magicAbsorb(int damage){
 if(!magicShield||playerHealth<=0)return damage;
 int reduced=damage;if(magicShield>1)reduced-=reduced/3;
 if(magicMana>=reduced*64){magicMana-=reduced*64;if(!magicMana)magicShield=0;return 0;}
 reduced-=magicMana/64;magicMana=magicShield=0;return reduced;
}
static ROM_CODE int magicGolemTarget(int x,int z,int playerDistance){
 int best=-1;for(int i=0;i<MAGIC_EFFECTS;i++)if(magicEffects[i].spell==SPELL_GOLEM){int d=distanceSq(x,z,magicEffects[i].x,magicEffects[i].z);if(d<playerDistance&&clearShot(x,z,magicEffects[i].x,magicEffects[i].z)){best=i;playerDistance=d;}}return best;
}
enum { HOSTILE_STREAM=2, HOSTILE_ACID=3, HOSTILE_MAGMA=4, ACID_POOL=129 };
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignAcidPool(int x,int z,unsigned intelligence,unsigned power){
 int n=magicEffect(SPELL_BLOOD_STAR,0,power,(x&~255)+128,(z&~255)+128,41+40*intelligence+randomN(15));
 if(n>=0){magicEffects[n].action=ACID_POOL;magicEffects[n].hp=63;}
}
static ROM_CODE int campaignHostileSegment(MagicBolt*b,int x,int z);
#endif
static ROM_CODE void magicTick(void){
 /* A rejected cast must not permanently mask pickup messages. */
 static u8 notice,noticeTicks;
 if(magicMessage!=notice){notice=magicMessage;noticeTicks=0;}
 if(magicMessage&&++noticeTicks>=40)magicMessage=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 townItemTick();
#endif
 magicTicks++;if(magicInfra)magicInfra--;for(int i=0;i<MONSTER_COUNT;i++)if(stoneTicks[i])stoneTicks[i]--;
 for(int i=0;i<MAGIC_EFFECTS;i++){
  MagicEffect*e=&magicEffects[i];int s=e->spell;if(!s)continue;e->age++;
  if(s!=SPELL_GOLEM&&(!e->ticks||!--e->ticks)){e->spell=0;continue;}
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(e->action==ACID_POOL){
   if((px>>8)==(e->x>>8)&&(pz>>8)==(e->z>>8)&&playerHealth>0){
    e->hp+=e->power;
    if(e->hp>=64){damageHeroElement(e->hp>>6,0,0);e->hp&=63;}
   }
   continue;
  }
  if(e->action==128){
   if((s==SPELL_LIGHTNING||s==SPELL_INFERNO)&&(px>>8)==(e->x>>8)&&(pz>>8)==(e->z>>8)){
    e->hp+=townMagicDamage(e->power,s);
    if(e->hp>=64){damageHeroElement(e->hp>>6,e->x-px,e->z-pz);e->hp&=63;}
   }
   if(s==SPELL_APOCALYPSE&&e->age==6&&distanceSq(e->x,e->z,px,pz)<180*180)damageHeroElement(townMagicDamage(e->power,s),0,0);
   if(s==SPELL_FLASH&&absi(px-e->x)<384&&absi(pz-e->z)<384){e->hp+=e->power;if(e->hp>=64){damageHeroElement(townMagicDamage(e->hp/64,s),px-e->x,pz-e->z);e->hp%=64;}}
   continue;
  }
#endif
  if(s==SPELL_FIREWALL||s==SPELL_INFERNO){if(!(e->ticks%4))magicBlast(e->x,e->z,e->power,s,0,0);continue;}
  if(s==SPELL_GUARDIAN){
   if(e->delay)e->delay--;
   /* Start the shot cadence when the summon animation completes. */
   int activeAge=e->age-GUARDIAN_SUMMON_TICKS;
   if(activeAge<0||e->ticks<=GUARDIAN_FADE_TICKS||activeAge%GUARDIAN_FIRE_INTERVAL)continue;
   int t=magicTarget(e->x,e->z,6*256,0);
   if(t>=0&&magicBolt(SPELL_FIREBOLT,e->level,e->power,e->x,e->z,enemies[t].x,enemies[t].z,80))e->delay=3;
   continue;
  }
  if(s==SPELL_GOLEM){
   if(e->hp<=0){e->spell=0;continue;}
   if(e->delay){if(e->action==2&&e->delay==5&&e->target>=0&&enemies[e->target].health>0&&!campaignHidden(&enemies[e->target])&&distanceSq(e->x,e->z,enemies[e->target].x,enemies[e->target].z)<365*365&&clearShot(e->x,e->z,enemies[e->target].x,enemies[e->target].z))magicHit(e->target,e->power+randomN(9),s);e->delay--;continue;}
   int t=magicTarget(e->x,e->z,8*256,0),tx=t<0?px:enemies[t].x,tz=t<0?pz:enemies[t].z;e->target=t;e->action=0;
   int d=distanceSq(e->x,e->z,tx,tz);if(t<0&&d<=512*512)continue;e->heading=direction(tx-e->x,tz-e->z);
   if(t>=0&&d<365*365){e->delay=12;e->action=2;continue;}
   for(int k=0;k<3;k++){int dir=(e->heading+(k==1?32:k==2?-32:0))&255,x=e->x+sine[dir],z=e->z+sine[(dir+64)&255];
    if(distanceSq(x,z,px,pz)>150*150&&magicFree(x,z)&&terrainPath(e->x,e->z,x,z,40)){e->x=x;e->z=z;e->heading=dir;e->action=1;break;}}
   e->delay=8;
  }
 }
 /* Preserve every Apocalypse position after death; consume at most four when
  * free effect slots exist. Damage was already applied on the cast tick. */
 int shown=0;for(int i=0;i<MONSTER_COUNT&&shown<4;i++)if(apocalypsePending[i>>3]&(1<<(i&7))){
  if(magicEffect(SPELL_APOCALYPSE,0,0,apocalypseX[i],apocalypseZ[i],15)<0)break;apocalypsePending[i>>3]&=~(1<<(i&7));shown++;}
 for(int n=0;n<MAGIC_NOVAS;n++){
  MagicNova*w=&magicNovas[n];if(!w->age)continue;if(w->age>MAGIC_NOVA_TICKS){w->age=0;continue;}
  int radius=w->age*MAGIC_NOVA_STEP,previous=radius-MAGIC_NOVA_STEP;
  for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0&&!(w->hit[i>>3]&(1<<(i&7)))){
   int d=distanceSq(w->x,w->z,enemies[i].x,enemies[i].z);if(d>radius*radius||(w->age>1&&d<=previous*previous))continue;
   w->hit[i>>3]|=1<<(i&7);if(clearShot(w->x,w->z,enemies[i].x,enemies[i].z)&&magicHitRoll(i))magicHit(i,w->power,SPELL_NOVA);
  }w->age++;
 }
 for(int i=0;i<MAGIC_BOLTS;i++){
  MagicBolt*b=&magicBolts[i];int s=b->spell;if(!s)continue;if(!b->ticks||!--b->ticks){
#if HW_FLOOR && CAMPAIGN_NATIVE
   if(b->owner==HOSTILE_ACID)campaignAcidPool(b->x>>8,b->z>>8,b->level,2);
#endif
   b->spell=0;continue;}b->age++;
  int x=b->x>>8,z=b->z>>8;
  if(s==SPELL_ELEMENTAL||s==SPELL_BONE_SPIRIT){int t=b->target;
   if(t<0||enemies[t].health<=0||campaignHidden(&enemies[t])||distanceSq(x,z,enemies[t].x,enemies[t].z)>8*256*8*256)t=magicTarget(x,z,8*256,0);
   b->target=t;if(t>=0){int dx=enemies[t].x-x,dz=enemies[t].z-z,m=absi(dx)>absi(dz)?absi(dx):absi(dz);if(m){b->vx=divi(dx*168,m);b->vz=divi(dz*168,m);}}
  }
  if(s==SPELL_CHARGED&&!(b->ticks%4)){int bend=(int)randomN(3)-1,v=b->vx;b->vx-=b->vz*bend/3;b->vz+=v*bend/3;}
  /* Straight bolts keep their velocity for their entire flight. First-tick
   * quantization remains identical; only steering spells need fresh angles. */
  if(b->age==1||s==SPELL_ELEMENTAL||s==SPELL_BONE_SPIRIT||(s==SPELL_CHARGED&&!(b->ticks%4)))
   b->heading=angle256(b->vx,b->vz);
  int ox=b->x,oz=b->z;
  if(magicTrailBolt(s)){
   b->trailX[1]=b->trailX[0];b->trailZ[1]=b->trailZ[0];
   b->trailX[0]=b->previousX;b->trailZ[0]=b->previousZ;
  }
  b->previousX=ox;b->previousZ=oz;
  for(int step=1;step<=4&&b->spell;step++){
   int nx=ox+b->vx*step*64,nz=oz+b->vz*step*64,xx=nx>>8,zz=nz>>8;
   if(!clearShot(b->x>>8,b->z>>8,xx,zz)){
#if HW_FLOOR && CAMPAIGN_NATIVE
    if(b->owner==HOSTILE_ACID){campaignAcidPool(b->x>>8,b->z>>8,b->level,2);b->spell=0;break;}
#endif
    if(s==SPELL_FIREBALL||s==SPELL_ELEMENTAL){if(!b->owner)magicBlast(b->x>>8,b->z>>8,b->power,s,1,s==SPELL_FIREBALL);magicEffect(SPELL_FIREBALL,0,0,b->x>>8,b->z>>8,15);}else if(s==SPELL_FIREBOLT||s==SPELL_HOLY||s==SPELL_BLOOD_STAR||s==SPELL_BONE_SPIRIT)magicEffect(s,0,0,b->x>>8,b->z>>8,s==SPELL_FIREBOLT?10:s==SPELL_BLOOD_STAR?7:8);b->spell=0;break;
   }
   b->x=nx;b->z=nz;
   if(b->owner){
#if HW_FLOOR && CAMPAIGN_NATIVE
    if(b->owner==HOSTILE_STREAM){
     if(campaignHostileSegment(b,xx,zz))b->spell=0;
     continue;
    }
#endif
    if(playerHealth>0&&distanceSq(xx,zz,px,pz)<=90*90){
#if HW_FLOOR && CAMPAIGN_NATIVE
     if(b->owner==HOSTILE_ACID){
      damageHeroElement(b->power,-b->vx,-b->vz);
      campaignAcidPool(xx,zz,b->level,2);b->spell=0;break;
     }
#endif
     damageHeroElement(townMagicDamage(b->power,b->spell),-b->vx,-b->vz);
     magicEffect(s,0,0,xx,zz,s==SPELL_FIREBALL?15:10);
     b->spell=0;
    }
    continue;
   }
   int cell=(zz>>8)*80+(xx>>8);if(cell==b->lastCell)continue;b->lastCell=cell;
   for(int j=0;j<MONSTER_COUNT;j++)if(enemies[j].health>0&&(enemies[j].x>>8)==(xx>>8)&&(enemies[j].z>>8)==(zz>>8)){
    if(campaignQuestProtected(j)||campaignNoMissile(&enemies[j]))continue;
    int ai=monsterTypes[enemies[j].type].ai;
#if HW_FLOOR && CAMPAIGN_NATIVE
    if(s==SPELL_HOLY&&enemies[j].type>=6&&!campaignMonsterUndead[enemies[j].type])continue;
#else
    if(s==SPELL_HOLY&&ai!=ZOMBIE&&ai!=SKELETON)continue;
#endif
    if(!magicHitRoll(j))break;
    unsigned health=enemies[j].health;
#if HW_FLOOR && CAMPAIGN_NATIVE
    health<<=campaignHPShift(enemies[j].type);
#endif
    unsigned power=s==SPELL_BONE_SPIRIT?health/(3*64):b->power;
    if(s==SPELL_FIREBALL){magicHit(j,power,s);magicBlast(xx,zz,power,s,1,1);magicEffect(SPELL_FIREBALL,0,0,xx,zz,15);}
    else if(s==SPELL_ELEMENTAL){magicBlast(xx,zz,power,s,1,0);magicEffect(SPELL_FIREBALL,0,0,xx,zz,15);}else magicHit(j,power,s);
    if(s!=SPELL_LIGHTNING&&s!=SPELL_CHAIN&&s!=SPELL_WAVE){if(s==SPELL_FIREBOLT||s==SPELL_HOLY||s==SPELL_BLOOD_STAR||s==SPELL_BONE_SPIRIT)magicEffect(s,0,0,xx,zz,s==SPELL_FIREBOLT?10:s==SPELL_BLOOD_STAR?7:8);b->spell=0;}break;
   }
  }
 }
}
static ROM_CODE void magicReset(void){
 for(int i=0;i<MAGIC_BOLTS;i++)magicBolts[i]=(MagicBolt){0};for(int i=0;i<MAGIC_EFFECTS;i++)magicEffects[i]=(MagicEffect){0};
 for(int i=0;i<MAGIC_NOVAS;i++)magicNovas[i]=(MagicNova){0};for(int i=0;i<3;i++)magicAllies[i]=(MagicAlly){0};
 for(int i=0;i<MONSTER_COUNT;i++)stoneTicks[i]=0;for(int i=0;i<(MONSTER_COUNT+7)/8;i++)apocalypsePending[i]=0;
 townPendingSlot=0;magicSelected=0;magicLevel=magicHeroLevel=1;magicStat=35;magicMana=PLAYER_MAX_MANA;
 magicShield=magicInfra=magicMenu=magicCasting=magicMessage=magicPortal=0;magicCasts=magicFailures=magicTicks=magicRemainder=0;
}

static ROM_CODE void magicAdvance(unsigned dt){magicRemainder+=dt*20;while(magicRemainder>=16384){magicRemainder-=16384;magicTick();}}
