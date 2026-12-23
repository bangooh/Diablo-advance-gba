#ifndef CAMPAIGN_BASE
#define CAMPAIGN_BASE(k) (k)
#endif
/* MAI_Cleaver, MAI_Bat, MAI_Snake and MAI_Zombie. See the pinned
 * monster_ai.c and monster.cpp. No new actor or save fields. A visible
 * target substitutes for the old tile-based sight/last-position pair. */
static ROM_CODE void campaignFamiliarLightning(int i,int tx,int tz);

static ROM_CODE void campaignBatDecision(int i,int dx,int dz,int length,int adjacent){
 Enemy*m=&enemies[i];
 unsigned intelligence=campaignMonsterIntelligence[m->type],roll=randomN(100);
 int previous=m->delayed==1;
 m->delayed=0;
 /* fear 1 and 2 are retreat steps. 3 belongs exclusively to a flying ray. */
 if(m->fear){
  int away=m->fear==1;
  m->fear=away?2:0;
  m->delayed=startWalk(i,(m->heading+(away?128:randomN(2)?32:-32))&255);
  return;
 }
 if(CAMPAIGN_BASE(m->type)==CAMPAIGN_MONSTER_GLOOM&&length>=5*256&&roll<4*intelligence+33&&
    campaignChargeStart(i,dx,dz,length))return;
 if(!adjacent){
  if((m->rally>20&&roll<intelligence+13)||(previous&&roll<intelligence+63))
   m->delayed=startWalk(i,m->heading);
  if(!m->delayed&&m->rally<255)m->rally++;
 }else if(roll<4*intelligence+8){
  state(m,ATTACK);m->fear=1;m->rally=0;
  if(CAMPAIGN_BASE(m->type)==CAMPAIGN_MONSTER_FAMILIAR)campaignFamiliarLightning(i,m->x+dx,m->z+dz);
 }
}

static ROM_CODE void campaignViperDecision(int i,int dx,int dz,int length,int adjacent){
 static const signed char turns[]={1,1,0,-1,-1,0};
 Enemy*m=&enemies[i];
 unsigned intelligence=campaignMonsterIntelligence[m->type],previous=m->delayed;
 m->delayed=0;
 if(adjacent){
  if(previous||randomN(100)<intelligence+20)state(m,ATTACK);
  else{m->wait=10-intelligence+randomN(10);m->delayed=1;}
  return;
 }
 if(length>=2*256&&length<3*256&&previous!=2&&campaignChargeStart(i,dx,dz,length))return;
 if(previous!=1&&randomN(100)<35-2*intelligence){
  m->wait=15-intelligence+randomN(10);m->delayed=1;return;
 }
 /* The continuous melee radius is smaller than two tiles. Close the final
  * fraction directly so a viper cannot orbit a target from just out of reach. */
 if(length<2*256){startWalk(i,m->heading);return;}
 unsigned step=m->healTries<6?m->healTries:0;
 m->healTries=step==5?0:step+1;
 unsigned desired=((m->heading>>5)+turns[step])&7,delta=(desired-m->rally)&7;
 if(delta)m->rally=delta==4?desired:(m->rally+(delta<4?1:7))&7;
 if(!campaignWalkExact(i,(m->rally&7)<<5))startWalk(i,m->heading);
}

static ROM_CODE void campaignRaiderDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];unsigned ai=monsterTypes[m->type].ai;
 int dx=tx-m->x,dz=tz-m->z,length=absi(dx)>absi(dz)?absi(dx):absi(dz);
 int adjacent=dx*dx+dz*dz<MELEE_RANGE_SQ;
 if(!clearShot(m->x,m->z,tx,tz))return;
 if(ai==CAMPAIGN_AI_ZOMBIE){
  unsigned intelligence=campaignMonsterIntelligence[m->type];
  if(randomN(100)>=2*intelligence+10)return;
  if(length>=(int)(2*intelligence+4)*256){
   int dir=randomN(100)<2*intelligence+20?randomN(8)<<5:m->heading;
   campaignWalkExact(i,dir);return;
  }
 }
 m->heading=direction(dx,dz);
 if(ai==CAMPAIGN_AI_BAT)campaignBatDecision(i,dx,dz,length,adjacent);
 else if(ai==CAMPAIGN_AI_SNAKE)campaignViperDecision(i,dx,dz,length,adjacent);
 else if(adjacent)state(m,ATTACK);
 else startWalk(i,m->heading);
}
