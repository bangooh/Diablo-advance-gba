/* MAI_SkelKing probabilities and native five-kind skeleton summon pool.
 * Continuous movement uses the same 256-unit tile step as other native AI. */
static ROM_CODE int campaignHP(unsigned kind);
static ROM_CODE int campaignKingDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];if(m->type!=CAMPAIGN_MONSTER_SKELETON_KING)return 0;
 int dx=tx-m->x,dz=tz-m->z,sight=clearShot(m->x,m->z,tx,tz);
 if(!sight)return 1;
 unsigned intelligence=campaignMonsterIntelligence[m->type],distance=(absi(dx)>absi(dz)?absi(dx):absi(dz))/256;
 int previous=m->delayed;m->delayed=0;m->heading=direction(dx,dz);unsigned roll=randomN(100);
 if(distance>=2&&(m->fear||(distance>=3&&randomN(4)==0))){
  if(!m->fear){m->fear=1+randomN(2);m->healTries=0;}
  if(m->healTries++>=2*distance)m->fear=0;
  else {m->delayed=startWalk(i,(m->heading+(m->fear==1?64:192))&255);if(!m->delayed)m->wait=10+randomN(10);return 1;}
 }else m->fear=0;
 if((distance>=3&&roll<4*intelligence+35)||roll<6){
  int x=m->x+sine[m->heading],z=m->z+sine[(m->heading+64)&255],slot=-1;
  for(int j=0;j<MONSTER_COUNT-1;j++)if(enemies[j].health<=0){slot=j;break;}
  if(slot>=0&&!occupied(x,z,i)&&terrainPath(m->x,m->z,x,z,40)){
   static const u8 kinds[]={CAMPAIGN_MONSTER_BURNING_DEAD_10,CAMPAIGN_MONSTER_BURNING_DEAD_CAPTAIN,CAMPAIGN_MONSTER_CORPSE_BOW,CAMPAIGN_MONSTER_HORROR_23,CAMPAIGN_MONSTER_BURNING_DEAD_22};
   Enemy*n=&enemies[slot];*n=(Enemy){0};n->x=x;n->z=z;n->type=kinds[randomN(5)];n->health=n->maxHealth=campaignHP(n->type);n->heading=m->heading;n->wait=17;
   if(monsterTypes[m->type].anim[SPECIAL].count)state(m,SPECIAL);else m->wait=18;
  }
  return 1;
 }
 if(distance>=2){unsigned move=randomN(100);if(move<intelligence+25||(previous&&move<intelligence+75))m->delayed=startWalk(i,m->heading);else m->wait=10+randomN(10);}
 else if(distanceSq(m->x,m->z,tx,tz)<360*360&&roll<intelligence+20)state(m,ATTACK);
 return 1;
}
