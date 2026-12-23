#include "counselor.inc"
/* Native ranged/boss decisions adapted to continuous256-unit tiles. */
static int campaignArcher(unsigned ai){return ai==CAMPAIGN_AI_SKELBOW||ai==CAMPAIGN_AI_GOATBOW;}
static int campaignCaster(unsigned ai){return ai==CAMPAIGN_AI_SUCC||ai==CAMPAIGN_AI_COUNSLR;}
static ROM_CODE int campaignRangedDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];unsigned ai=monsterTypes[m->type].ai;
 if(m->type<6||(!campaignArcher(ai)&&!campaignCaster(ai)&&ai!=CAMPAIGN_AI_DIABLO))return 0;
 int dx=tx-m->x,dz=tz-m->z,sight=clearShot(m->x,m->z,tx,tz);
 unsigned distance=(absi(dx)>absi(dz)?absi(dx):absi(dz))/256,intelligence=campaignMonsterIntelligence[m->type];
 m->heading=direction(dx,dz);
 if(ai==CAMPAIGN_AI_DIABLO){
  unsigned roll=randomN(100);
  if(sight&&((distance>=3&&roll<25)||roll<20)){state(m,SPECIAL);return 1;}
  if(distance>=2)startWalk(i,m->heading);else if(roll<90)state(m,ATTACK);
  if(m->state==STAND)m->wait=5+randomN(10);return 1;
 }
 if(ai==CAMPAIGN_AI_COUNSLR){counselDecision(i,sight,distance,intelligence);return 1;}
 if(!sight){startWalk(i,m->heading);return 1;}
 if(distance<4&&randomN(100)<10*(intelligence+7)&&startWalk(i,(m->heading+128)&255))return 1;
 state(m,ATTACK);return 1;
}
