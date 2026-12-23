/* The 20-frame CL2 dissolve runs forwards when leaving and backwards
 * on return. All transition fields live in the normal saved Enemy tail.
 * fear 1/2 = circling side, 3 = retreat. healTries counts steps. */
enum { COUNSEL_IN=5, COUNSEL_OUT=6 };
static ROM_CODE void counselFade(Enemy*m){
 if(m->rally==COUNSEL_OUT){
  if(m->frame+1<monsterTypes[m->type].anim[SPECIAL].count){m->frame++;return;}
  m->rally=SNEAK_HIDDEN;
 }else{
  if(m->frame){m->frame--;return;}
  m->rally=SNEAK_VISIBLE;
 }
 state(m,STAND);
}
static ROM_CODE void counselDelay(Enemy*m,int ticks){
 if(m->type!=CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS){m->wait=ticks+1;m->delayed=2;}
}
static ROM_CODE void counselDecision(int i,int sight,int distance,unsigned intelligence){
 Enemy*m=&enemies[i];int dir=m->heading;
 int after=m->delayed==2;m->delayed=0;
 unsigned roll=randomN(100);
 if(m->fear){
  /* Bound attempts even when blocked, so invulnerability must end. */
  int limit=m->fear==3?4:2*distance;
  if(limit>20)limit=20;
  if(m->healTries++<limit&&(m->fear==3||(distance>=2&&sight))){
   if(m->fear==3?startWalk(i,(dir+128)&255):campaignRoundWalk(i,dir))return;
  }
  m->fear=m->healTries=0;m->rally=COUNSEL_IN;state(m,SPECIAL);
  m->frame=monsterTypes[m->type].anim[SPECIAL].count-1;return;
 }
 if(!sight){startWalk(i,dir);return;}
 if(distance>=2){
  if(roll<5*(intelligence+10)){state(m,ATTACK);return;}
  if(randomN(100)<30)m->fear=1+randomN(2);
 }else if(m->health<m->maxHealth/2)m->fear=3;
 else if(after||roll<2*intelligence+20){
  /* Cast Flash now and suppress the normal strike on the impact pose. */
  campaignNativeStrike(i,0);m->delayed=1;state(m,ATTACK);return;
 }
 if(m->fear){m->healTries=0;m->rally=COUNSEL_OUT;state(m,SPECIAL);}
 else counselDelay(m,2*(5-intelligence)+randomN(10));
}
