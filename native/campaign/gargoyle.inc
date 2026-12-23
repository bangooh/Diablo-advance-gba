/* Native folded statue -> wake -> retreat/heal -> wake cycle.
 * Family-exclusive Enemy bytes retain the state in existing save records:
 * rally=goal, healTries=animation timer, fear=healing divisor. */
static ROM_CODE void campaignGargoyleWake(Enemy*m){
 const MonsterAnim*a=&monsterTypes[m->type].anim[SPECIAL];
 m->rally=1;m->wait=m->delayed=0;m->healTries=a->count*a->rate;
 state(m,SPECIAL);
}
static ROM_CODE int campaignGargoyleTick(int i){
 Enemy*m=&enemies[i];const MonsterType*t=&monsterTypes[m->type];
 if(t->ai!=CAMPAIGN_AI_GARG||m->health<=0)return 0;
 const MonsterAnim*a=&t->anim[SPECIAL];
 if(!m->rally){
  state(m,SPECIAL);unsigned radius=(campaignMonsterIntelligence[m->type]+2)*256;
  if(absi(px-m->x)<radius&&absi(pz-m->z)<radius&&clearShot(m->x,m->z,px,pz))campaignGargoyleWake(m);
  return 1;
 }
 if(m->healTries){
  --m->healTries;unsigned f=m->healTries/a->rate;
  m->state=SPECIAL;m->clock=0;m->frame=m->rally==2?f:a->count-1-f;
  if(!m->healTries&&m->rally==1)state(m,STAND);return 1;
 }
 if(m->rally==2){
  m->state=SPECIAL;m->frame=m->clock=0;
  unsigned divisor=m->fear>=4&&m->fear<=8?m->fear:4;
  m->health+=m->maxHealth/(16*divisor);
  if(m->health>=m->maxHealth){m->health=m->maxHealth;campaignGargoyleWake(m);}return 1;
 }
 return 0;
}
static ROM_CODE int campaignGargoyleDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];if(monsterTypes[m->type].ai!=CAMPAIGN_AI_GARG)return 0;
 if(m->health<m->maxHealth/2)m->delayed=1;
 if(!m->delayed)return 0;
 int dx=absi(tx-m->x),dz=absi(tz-m->z),distance=(dx>dz?dx:dz)/256;
 if(distance>=campaignMonsterIntelligence[m->type]+2){
  const MonsterAnim*a=&monsterTypes[m->type].anim[SPECIAL];m->rally=2;m->delayed=0;m->fear=4+randomN(5);m->healTries=a->count*a->rate;state(m,SPECIAL);return 1;
 }
 if(startWalk(i,(direction(tx-m->x,tz-m->z)+128)&255))return 1;
 m->delayed=0;return 0;
}
