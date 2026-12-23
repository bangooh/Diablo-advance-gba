#ifndef CAMPAIGN_BASE
#define CAMPAIGN_BASE(k) (k)
#endif
/* Hidden, Stalker, Unseen, Illusion Weaver. These have the 15-pose native
 * dissolve clip. The stored frame runs forward to appear, back to vanish.
 * rally holds visibility, fear counts retreat attempts, healTries is idle
 * time, delayed remembers a walk. All four bytes survive floor travel. */
enum { SNEAK_VISIBLE=1,SNEAK_HIDDEN,SNEAK_APPEARING,SNEAK_VANISHING };

static int campaignSneak(const Enemy*m){
 return monsterTypes[m->type].ai==CAMPAIGN_AI_SNEAK;
}
static int counselor(const Enemy*m){return monsterTypes[m->type].ai==CAMPAIGN_AI_COUNSLR;}
static int counselRelocating(const Enemy*m){return m->fear&&counselor(m);}
static int campaignHidden(const Enemy*m){
 return m->health>0&&((campaignSneak(m)&&(m->rally==0||m->rally==SNEAK_HIDDEN))||(m->rally==SNEAK_HIDDEN&&counselor(m)));
}
static int campaignCharging(const Enemy*m){
 return m->fear==3&&(CAMPAIGN_BASE(m->type)==CAMPAIGN_MONSTER_GLOOM||monsterTypes[m->type].ai==CAMPAIGN_AI_RHINO||monsterTypes[m->type].ai==CAMPAIGN_AI_SNAKE);
}
static int campaignNoMissile(const Enemy*m){
 /* An untargeted shot can still reveal a hidden creature. A retreating
  * Illusion Weaver and a charging actor have separate missile immunity. */
 return m->fear&&(CAMPAIGN_BASE(m->type)==CAMPAIGN_MONSTER_ILLUSION_WEAVER||campaignCharging(m)||counselor(m));
}
static int campaignNoStone(const Enemy*m){
 return campaignCharging(m)||((campaignSneak(m)||counselor(m))&&(m->state==SPECIAL||campaignHidden(m)));
}
static ROM_CODE void campaignSneakReveal(Enemy*m){
 m->rally=SNEAK_VISIBLE;m->fear=1;m->healTries=m->delayed=m->wait=0;
}
static ROM_CODE void campaignSneakFade(Enemy*m){
 /* A spell can interrupt an older save's transition. Never leave such a
  * record invisible and unable to exit its special animation. */
 if(m->rally==SNEAK_VANISHING){
  if(m->frame){m->frame--;return;}
  m->rally=SNEAK_HIDDEN;
 }else{
  if(m->frame+1<monsterTypes[m->type].anim[SPECIAL].count){m->frame++;return;}
  m->rally=SNEAK_VISIBLE;
 }
 state(m,STAND);
}
static ROM_CODE void campaignSneakDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];
 int dx=tx-m->x,dz=tz-m->z;
 unsigned distance=(absi(dx)>absi(dz)?absi(dx):absi(dz))/256;
 if(!clearShot(m->x,m->z,tx,tz))return;
 unsigned intelligence=campaignMonsterIntelligence[m->type],threshold=5-intelligence;
 int previous=m->delayed,dir=direction(dx,dz);
 m->delayed=0;
 if(distance>=threshold+3||m->fear>9)m->fear=0;
 if(m->fear){
  dir=(dir+128)&255;
  if(CAMPAIGN_BASE(m->type)==CAMPAIGN_MONSTER_UNSEEN)dir=(dir+(randomN(2)?32:-32))&255;
 }
 m->heading=dir;
 unsigned roll=randomN(100);
 if(m->healTries<255)m->healTries++;
 int hidden=campaignHidden(m);
 if((hidden&&distance<threshold)||(!hidden&&distance>=threshold+1)){
  state(m,SPECIAL);m->healTries=0;
  m->rally=hidden?SNEAK_APPEARING:SNEAK_VANISHING;
  if(!hidden)m->frame=monsterTypes[m->type].anim[SPECIAL].count-1;
  return;
 }
 int adjacent=dx*dx+dz*dz<MELEE_RANGE_SQ;
 if(m->fear||(!adjacent&&((m->healTries>20&&roll<4*intelligence+14)||(previous&&roll<4*intelligence+64)))){
  if(m->fear)m->fear++;
  if(startWalk(i,dir)){m->delayed=1;m->healTries=0;return;}
 }
 if(!hidden&&adjacent&&roll<4*intelligence+10){
  m->heading=direction(dx,dz);m->healTries=0;state(m,ATTACK);
 }
}
