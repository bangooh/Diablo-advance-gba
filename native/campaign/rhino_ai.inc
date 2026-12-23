#ifndef CAMPAIGN_BASE
#define CAMPAIGN_BASE(k) (k)
#endif
/* MAI_Rhino/MI_Rhino adapted from the pinned 20 Hz port.
 * Fixed direction at launch; 128 world units per tick (one tile/two ticks).
 * Exclusive existing Enemy fields store Q8 velocity/position and ray budget. */
static ROM_CODE void campaignRhinoImpact(int i);
static ROM_CODE int campaignChargeBlocked(int i,int x,int z){
 Enemy*m=&enemies[i];if(!terrainPath(m->x,m->z,x,z,40)||propBlocks(x,z,40))return 1;
 for(int j=0;j<MONSTER_COUNT;j++)if(j!=i&&enemies[j].health>0){Enemy*n=&enemies[j];int xx=n->state==WALK?n->toX:n->x,zz=n->state==WALK?n->toZ:n->z;if(distanceSq(x,z,xx,zz)<128*128)return 1;}
 return 0;
}
static ROM_CODE void campaignRhinoStop(Enemy*m){
 m->fear=m->rally=m->delayed=0;m->fromX=m->toX=m->x;m->fromZ=m->toZ=m->z;m->wait=1;
 if(monsterTypes[m->type].ai==CAMPAIGN_AI_RHINO)state(m,STAND);
 else{m->delayed=2;state(m,HIT);} /* Bat/viper charge recovery. */
}
static ROM_CODE int campaignRhinoTick(int i){
 Enemy*m=&enemies[i];if(m->fear!=3)return 0;
 unsigned ai=monsterTypes[m->type].ai;
 if(ai!=CAMPAIGN_AI_RHINO&&ai!=CAMPAIGN_AI_SNAKE&&CAMPAIGN_BASE(m->type)!=CAMPAIGN_MONSTER_GLOOM)return 0;
 if(m->health<=0||m->state==HIT){m->fear=m->rally=0;return 0;}
 if(!m->rally--){campaignRhinoStop(m);return 1;}
 int qx=m->toX+m->fromX,qz=m->toZ+m->fromZ,x=qx>>8,z=qz>>8;
 if(campaignChargeBlocked(i,x,z)){campaignRhinoStop(m);return 1;}
 int tx=px,tz=pz;magicEnemyDestination(i,&tx,&tz);
 if(playerHealth>0&&distanceSq(x,z,tx,tz)<150*150){
  campaignRhinoStop(m);
  /* Gloom has no collision hit. Vipers attack after recovering, without
   * the horned demon's secondary damage, knockback or player stun. */
  if(ai==CAMPAIGN_AI_RHINO)campaignRhinoImpact(i);
  return 1;
 }
 m->x=x;m->z=z;m->toX=qx;m->toZ=qz;
 const MonsterAnim*a=&monsterTypes[m->type].anim[m->state];
 if(++m->clock>=a->rate){m->clock=0;if(++m->frame>=a->count)m->frame=0;}return 1;
}
static ROM_CODE int campaignChargeStart(int i,int dx,int dz,int length){
 Enemy*m=&enemies[i];int steps=(length+127)/128;
 for(int n=1;n<=steps;n++)if(campaignChargeBlocked(i,m->x+divi(dx*n,steps),m->z+divi(dz*n,steps)))return 0;
 m->fear=3;m->rally=160;m->fromX=divi(dx*32768,length);m->fromZ=divi(dz*32768,length);
 m->toX=m->x*256;m->toZ=m->z*256;
 state(m,monsterTypes[m->type].anim[SPECIAL].count?SPECIAL:STAND);campaignRhinoTick(i);return 1;
}
static ROM_CODE int campaignRhinoDecision(int i,int tx,int tz){
 Enemy*m=&enemies[i];if(monsterTypes[m->type].ai!=CAMPAIGN_AI_RHINO)return 0;
 int dx=tx-m->x,dz=tz-m->z,length=absi(dx)>absi(dz)?absi(dx):absi(dz);
 if(!clearShot(m->x,m->z,tx,tz))return 1;
 unsigned distance=length/256,intelligence=campaignMonsterIntelligence[m->type],roll=randomN(100);
 int previous=m->delayed;m->delayed=0;m->heading=direction(dx,dz);
 if(distance>=2&&(m->fear||(distance>=5&&randomN(4)!=0))){
  if(!m->fear){m->fear=1+randomN(2);m->healTries=0;}
  if(m->healTries++<2*distance){m->delayed=campaignRoundWalk(i,m->heading);if(!m->delayed)m->wait=10+randomN(10);return 1;}
 }
 m->fear=0;
 if(distance>=5&&roll<2*intelligence+43&&campaignChargeStart(i,dx,dz,length))return 1;
 if(distance>=2){unsigned v=randomN(100);if(v<2*intelligence+33||(previous&&v<2*intelligence+83))m->delayed=startWalk(i,m->heading);else m->wait=10+randomN(10);}
 else if(distanceSq(m->x,m->z,tx,tz)<360*360&&roll<2*intelligence+28)state(m,ATTACK);
 return 1;
}
