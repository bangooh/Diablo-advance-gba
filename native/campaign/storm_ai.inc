/* MAI_RoundRanged. Visibility replaces room IDs in the continuous map.
 * fear 1/2 selects the circling side, healTries counts tangent steps.
 * The Inferno cast holds the impact pose for 14 additional simulation ticks. */
static int campaignAcid(unsigned ai){
#ifdef CAMPAIGN_AI_ACIDUNIQ
 if(ai==CAMPAIGN_AI_ACIDUNIQ)return 1;
#endif
 return ai==CAMPAIGN_AI_ACID;
}
static int campaignSpitter(unsigned ai){return campaignAcid(ai)||ai==CAMPAIGN_AI_MAGMA;}
static ROM_CODE void campaignAcidPool(int x,int z,unsigned intelligence,unsigned power);
static ROM_CODE void campaignStormDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];
 if(!clearShot(m->x,m->z,tx,tz))return;
 int dx=tx-m->x,dz=tz-m->z;
 unsigned distance=(absi(dx)>absi(dz)?absi(dx):absi(dz))/256;
 unsigned intelligence=campaignMonsterIntelligence[m->type];
#ifdef CAMPAIGN_AI_ACIDUNIQ
 /* MAI_AcidUniq calls MAI_Ranged with the special ranged animation.
  * Only regular ranged attacks get the post-shot MM_RATTACK delay. */
 if(monsterTypes[m->type].ai==CAMPAIGN_AI_ACIDUNIQ){
  int dir=direction(dx,dz);m->heading=dir;
  if(distance<4&&randomN(100)<10*(intelligence+7)&&startWalk(i,(dir+128)&255))return;
  state(m,SPECIAL);return;
 }
#endif
 unsigned roll=randomN(10000);
 unsigned ai=monsterTypes[m->type].ai;
 int flame=ai==CAMPAIGN_AI_MEGA;
 /* Acid uses half the normal circling and ranged thresholds. */
 unsigned chance=ai==CAMPAIGN_AI_ACID?250:500;
 int dir=direction(dx,dz);m->heading=dir;
 if(distance>=2&&(m->fear||(distance>=3&&(flame||!randomN(ai==CAMPAIGN_AI_ACID?8:4))))){
  if(!m->fear){m->healTries=0;m->fear=1+randomN(2);}
  if(m->healTries<2*distance||!campaignCanStep(i,dir)){
   if(m->healTries<255)m->healTries++;
   if(!flame&&roll<chance*(intelligence+1))state(m,SPECIAL);
   else campaignRoundWalk(i,dir);
   return;
  }
 }
 m->fear=0;
 if((distance>=3&&roll<chance*(intelligence+2))||roll<chance*(intelligence+1)||
    (flame&&distance<=4&&!randomN(2)))state(m,SPECIAL);
 else if(dx*dx+dz*dz>=MELEE_RANGE_SQ)startWalk(i,dir);
 else if(roll<1000*(intelligence+6))state(m,ATTACK);
 if(m->state==STAND)m->wait=5+randomN(10);
}
