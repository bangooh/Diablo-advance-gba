/* Pinned monster_ai.c: MAI_Fat and MAI_Round(TRUE).
 * Goal bytes are family-exclusive: rally=idle, fear=circle side,
 * healTries=circle steps, delayed=previous successful walk.
 * Visibility substitutes for native room IDs in continuous geometry. */
static ROM_CODE int campaignCanStep(int i,int dir){
 Enemy*m=&enemies[i];
 int x=m->x+sine[dir],z=m->z+sine[(dir+64)&255];
 return !occupied(x,z,i)&&terrainPath(m->x,m->z,x,z,40);
}
static ROM_CODE int campaignWalkExact(int i,int dir){
 Enemy*m=&enemies[i];dir&=255;
 int x=m->x+sine[dir],z=m->z+sine[(dir+64)&255];
 if(occupied(x,z,i)||!terrainPath(m->x,m->z,x,z,40))return 0;
 m->heading=dir;m->fromX=m->x;m->fromZ=m->z;m->toX=x;m->toZ=z;state(m,WALK);return 1;
}
static ROM_CODE int campaignRoundWalk(int i,int dir){
 Enemy*m=&enemies[i];int turn=m->fear==2?32:-32,tangent=dir-2*turn;
 for(int n=0;n<3;n++)if(campaignWalkExact(i,tangent+n*turn))return 1;
 m->fear=m->fear==2?1:2;return startWalk(i,(tangent+128)&255);
}
static ROM_CODE int campaignMeleeDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];unsigned ai=monsterTypes[m->type].ai;
 if(ai!=CAMPAIGN_AI_FAT&&ai!=CAMPAIGN_AI_GOATMC)return 0;
 int dx=tx-m->x,dz=tz-m->z;
 if(!clearShot(m->x,m->z,tx,tz))return 1;
 unsigned intelligence=campaignMonsterIntelligence[m->type],roll=randomN(100);
 unsigned distance=(absi(dx)>absi(dz)?absi(dx):absi(dz))/256;
 int previous=m->delayed;m->delayed=0;m->heading=direction(dx,dz);
 if(m->rally<255)m->rally++;
 if(ai==CAMPAIGN_AI_GOATMC){
  if(distance>=2&&(m->fear||(distance>=4&&randomN(4)==0))){
   if(!m->fear){m->fear=1+randomN(2);m->healTries=0;}
   if(m->healTries++<2*distance){
    m->delayed=campaignRoundWalk(i,m->heading);if(!m->delayed)m->wait=10+randomN(10);return 1;
   }
  }
  m->fear=0;
 }
 if(distance>=2){
  unsigned threshold=ai==CAMPAIGN_AI_FAT?4*intelligence+20:2*intelligence+28;
  if((m->rally>20&&roll<threshold)||(previous&&roll<threshold+50))m->delayed=startWalk(i,m->heading);
 }else if(distanceSq(m->x,m->z,tx,tz)<360*360){
  unsigned threshold=ai==CAMPAIGN_AI_FAT?4*intelligence+15:2*intelligence+23;
  int special=0,attack=0;
  if(roll<threshold){attack=1;if(ai==CAMPAIGN_AI_GOATMC&&m->health*2<m->maxHealth&&randomN(2))special=1;}
  else if(ai==CAMPAIGN_AI_FAT&&roll<threshold+5)special=1;
  if(special&&monsterTypes[m->type].anim[SPECIAL].count){state(m,SPECIAL);m->rally=0;}
  else if(attack){state(m,ATTACK);m->rally=0;}
 }
 return 1;
}
