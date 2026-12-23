/* Native Arrow / level-one Firebolt rules, adapted to this continuous world.
 * Sources: original AddArrow/AddFirebolt/MI_* and GBA arrows.c/spells.c.
 * Collision is subdivided at >=80 Hz, independent of rendered frame rate. */
#define PROJECTILE_COUNT 8
enum { BOLT_ARROW, BOLT_FIRE, BOLT_IMPACT };
enum { MAGIC_PROJECTILE_HEIGHT=224, MAGIC_LOW_PROJECTILE_HEIGHT=164, ROGUE_ARROW_HEIGHT=220 };
typedef struct {
 int x,z,vx,vz,carryX,carryZ,age,startX,startZ,firstDt;
 int damage;short lastEnemy;
 u16 fire,lightning;u8 knockback;
 u8 active,kind,heading,height;
} Projectile;
static Projectile projectiles[PROJECTILE_COUNT];
static unsigned projectileShots,projectileHits,projectileMisses;
static int attackAimX,attackAimZ,attackAimHeading,attackAimTarget;
enum {
 BARRAGE_ARROWS=10, BARRAGE_RELEASE=2458, BARRAGE_INTERVAL=4916,
 BARRAGE_RECOVERY=5*16384
};
#define BARRAGE_HP_COST ((PLAYER_MAX_HP*30+50)/100)
static int barrageTarget,barrageShotsLeft,barrageUntilShot;
static unsigned barrageRecovery;
static ROM_CODE void resetProjectiles(void){
 campaignRecoveryTicks=blockImpact=0;
 for(int i=0;i<PROJECTILE_COUNT;i++)projectiles[i]=(Projectile){0};
 projectileShots=projectileHits=projectileMisses=0;
 barrageTarget=-1;barrageShotsLeft=barrageUntilShot=0;barrageRecovery=0;
}
static int rangedFrame(void){
 int time=attackTime;
 if(barrageShotsLeft){
  int elapsed=BARRAGE_RELEASE-barrageUntilShot;
  if(elapsed<0)elapsed+=BARRAGE_INTERVAL;
  time=elapsed*2;
 }
 int n=divi(time*20,16384);return n<12?n:11;
}
static int rangedCone(int dx,int dz){
 int f=(dx*sine[heading]+dz*sine[(heading+64)&255])>>8;
 int side=(dx*sine[(heading+64)&255]-dz*sine[heading])>>8;
 return f>0&&absi(side)*2<f;
}
static ROM_CODE int findRangedTarget(int frontalOnly){
 int best=VISIBILITY_RADIUS_SQ,target=-1;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0){
  int dx=enemies[i].x-px,dz=enemies[i].z-pz,d=dx*dx+dz*dz;
  if(d>=best)continue;
  if(frontalOnly&&!rangedCone(dx,dz))continue;
  if(playerCanTarget(i,d)){target=i;best=d;}
 }
 return target;
}
static ROM_CODE int aimRanged(void){
 int target=findRangedTarget(1);
 attackAimHeading=heading;attackAimTarget=target;
 attackAimX=target<0?px+16*sine[heading]:enemies[target].x;
 attackAimZ=target<0?pz+16*sine[(heading+64)&255]:enemies[target].z;
 return target;
}
static int angle256(int dx,int dz){
 /* The sine table is symmetric. A non-axis vector's maximum dot product
  * lies in its own quadrant. Keep ascending order for identical tie breaks.
  * Rounded table plateaus reach the axes two entries early. */
 if(!dx)return dz<0?126:0;
 if(!dz)return dx<0?190:62;
 int first=dx>0?(dz>0?0:64):(dz<0?128:192);
 int best=-2147483647,angle=first;
 for(int a=first;a<first+64;a++){int dot=dx*sine[a]+dz*sine[(a+64)&255];if(dot>best){best=dot;angle=a;}}
 return angle;
}
static ROM_CODE void rogueArrowOrigin(int *x,int *z){
 /* Bow grip, relative to the foot anchor of Rogue bow release frame 6. */
 static const signed char grip[8][2]={
  {-9,-54},{-26,-46},{-29,-55},{-17,-62},
  {5,-51},{22,-58},{25,-50},{15,-42}
 };
 int facing=(4+((heading-yaw+16)&255)/32)&7;
 int scale=465*CAMERA_FOCAL*256/(CAMERA_ACTIVE_DEPTH*99*CAMERA_FOCAL_UNIT);
 int screenX=(grip[facing][0]*scale)>>8;
 int screenRise=((-grip[facing][1])*scale)>>8;
 int forward=planeForward(screenRise,ROGUE_ARROW_HEIGHT,planeDenominator(screenRise));
 int depth=cameraDepth(forward,ROGUE_ARROW_HEIGHT);
 int side=cameraScreenRay(screenX*depth);
 int s=sine[yaw&255],c=sine[(yaw+64)&255];
 *x=px+((side*c+forward*s)>>8);
 *z=pz+((forward*c-side*s)>>8);
}
static ROM_CODE int spawnRanged(int elapsedSinceRelease,int onlyTarget){
 int slot=-1;for(int i=0;i<PROJECTILE_COUNT;i++)if(!projectiles[i].active){slot=i;break;}if(slot<0)return 0;
 int kind=playerClass==1?BOLT_ARROW:BOLT_FIRE;
 int x=px,z=pz;
 if(kind==BOLT_ARROW){
  rogueArrowOrigin(&x,&z);
  /* Keep point-blank targets and walls between the player and the bow grip
   * on the collision path. */
  if(distanceSq(px,pz,attackAimX,attackAimZ)<=distanceSq(px,pz,x,z)||!clearShot(px,pz,x,z)){x=px;z=pz;}
 }
 int dx=attackAimX-x,dz=attackAimZ-z;
 unsigned length=root(dx*dx+dz*dz);
 if(!length){dx=sine[heading];dz=sine[(heading+64)&255];length=root(dx*dx+dz*dz);}
 /* Original v=32 arrow and v=18 Firebolt, at 20 ticks/s. In orthogonal
  * tile units speed=v/(32*sqrt(2)); Q4 world-units/s avoids float at runtime. */
 int speed=kind==BOLT_ARROW?57926:32583;
#if HW_FLOOR && CAMPAIGN_NATIVE
 /* The native random-arrow power samples 16..47 at launch (normal 32). */
 if(kind==BOLT_ARROW&&(townEffects.special_flags&ITEM_RANDOM_ARROW))
  speed=(57926*(16+(item_seed(logicTicks^projectileShots)&31))+16)>>5;
#endif
 Projectile*p=&projectiles[slot];*p=(Projectile){0};
 p->x=x*256;p->z=z*256;p->startX=px;p->startZ=pz;
 p->vx=divi(dx*speed,length);p->vz=divi(dz*speed,length);
 p->damage=(kind==BOLT_ARROW?1+randomN(4)+2*equippedUpgrade[1]:randomN(10)+(35>>3)+1+1)*64;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(kind==BOLT_ARROW){unsigned seed=randomN(65536);p->damage=townWeaponDamage(seed,1)*64;p->fire=townElementRoll(seed,1,0);p->lightning=townElementRoll(seed,1,1);p->knockback=!!(townEffects.combat_flags&8);}
#endif
 p->kind=kind;p->heading=angle256(dx,dz);p->height=kind==BOLT_ARROW?ROGUE_ARROW_HEIGHT:MAGIC_PROJECTILE_HEIGHT;
 /* Encoding the locked target in negative values keeps the normal arrow's
  * collision history and preserves the projectile layout used by fixtures. */
 p->lastEnemy=onlyTarget<0?-1:-2-onlyTarget;
 p->firstDt=elapsedSinceRelease;p->active=1;projectileShots++;
 if(kind==BOLT_ARROW)audioPlay(AUDIO_BOW,AUDIO_COMBAT);
 return 1;
}
static void fireRanged(int elapsedSinceRelease){spawnRanged(elapsedSinceRelease,-1);}
static void finishBarrage(void){
 barrageTarget=-1;barrageShotsLeft=barrageUntilShot=0;barrageRecovery=BARRAGE_RECOVERY;
}
static FULL_WIDTH_ROM_CODE void checkBarrageTarget(void){
 if(!barrageShotsLeft)return;
 if(playerHealth<=0){barrageTarget=-1;barrageShotsLeft=barrageUntilShot=0;return;}
 const Enemy*m=&enemies[barrageTarget];
 if(playerCanTarget(barrageTarget,distanceSq(px,pz,m->x,m->z)))return;
 int target=findRangedTarget(0);
 if(target<0){finishBarrage();return;}
 barrageTarget=target;
 heading=angle256(enemies[target].x-px,enemies[target].z-pz);
}
static ROM_CODE void shootBarrageArrow(void){
 const Enemy *target=&enemies[barrageTarget];
 attackAimX=target->x;attackAimZ=target->z;
 if(!spawnRanged(-1,barrageTarget))return;
 if(--barrageShotsLeft)barrageUntilShot=BARRAGE_INTERVAL;
 else finishBarrage();
}
static int projectileHit(Projectile*p,int enemy){
 Enemy*m=&enemies[enemy];const MonsterType*t=&monsterTypes[m->type];int chance;
 if(p->kind==BOLT_ARROW){
  int distance=absi(m->x-p->startX);if(absi(m->z-p->startZ)>distance)distance=absi(m->z-p->startZ);distance>>=8;
  chance=townEffects.stats[2]+campaignHeroes[playerClass].level+50+(playerClass==1?20:0)+townEffects.to_hit+townEffects.armor_pierce-distance*distance/2-t->armor;
 }else chance=35-2*t->level+50+20;
 if(chance<5)chance=5;if(chance>95)chance=95;
 p->lastEnemy=enemy;
 if((int)randomN(100)>=chance){projectileMisses++;return 0;}
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(p->kind==BOLT_ARROW){townWeaponHit(enemy,p->damage/64,p->fire,p->lightning);if(p->knockback)townKnockback(enemy,p->startX,p->startZ);}else hurtEnemy(enemy,p->damage);
#else
 hurtEnemy(enemy,p->damage);
#endif
 if(p->kind==BOLT_ARROW)townWear(1);projectileHits++;hits++;
 if(p->kind==BOLT_FIRE){p->kind=BOLT_IMPACT;p->age=0;p->vx=p->vz=0;}
 else p->active=0;
 return 1;
}
static void updateProjectiles(unsigned dt){
 for(int i=0;i<PROJECTILE_COUNT;i++){
  Projectile*p=&projectiles[i];if(!p->active)continue;
  unsigned elapsed=dt;if(p->firstDt>=0){elapsed=p->firstDt;p->firstDt=-1;}
  p->age+=elapsed;
  if(p->kind==BOLT_IMPACT){if(p->age>=8192)p->active=0;continue;}
  int onlyTarget=p->active==2?-1:-2-p->lastEnemy;
  if(p->age>=(onlyTarget>=0?32768:209716)){p->active=0;continue;}
  int qx=p->vx*(int)elapsed+p->carryX,qz=p->vz*(int)elapsed+p->carryZ;
  int deltaX=qx/1024,deltaZ=qz/1024;p->carryX=qx%1024;p->carryZ=qz%1024;
  int oldX=p->x,oldZ=p->z,endX=oldX+deltaX,endZ=oldZ+deltaZ;
  int x0=(oldX<endX?oldX:endX)/256-90,x1=(oldX>endX?oldX:endX)/256+90;
  int z0=(oldZ<endZ?oldZ:endZ)/256-90,z1=(oldZ>endZ?oldZ:endZ)/256+90;
  u8 candidates[MONSTER_COUNT];int count=0;
  if(onlyTarget>=0){
   if(enemies[onlyTarget].health>0&&!campaignQuestProtected(onlyTarget)&&!campaignNoMissile(&enemies[onlyTarget]))candidates[count++]=onlyTarget;
  }else for(int j=0;j<MONSTER_COUNT;j++){Enemy*m=&enemies[j];if(m->health>0&&m->x>=x0&&m->x<=x1&&m->z>=z0&&m->z<=z1&&!campaignQuestProtected(j)&&!campaignNoMissile(m))candidates[count++]=j;}
  int steps=((elapsed*80)+16383)/16384;if(steps<1)steps=1;
  for(int s=1;s<=steps&&p->active&&p->kind!=BOLT_IMPACT;s++){
   int previousX=p->x,previousZ=p->z;
   p->x=oldX+divi(deltaX*s,steps);p->z=oldZ+divi(deltaZ*s,steps);int x=p->x/256,z=p->z/256;
   if(x<64||z<64||x>80*256-64||z>80*256-64){p->active=0;break;}
   if(!clearShot(previousX/256,previousZ/256,x,z)){
    p->x=previousX;p->z=previousZ;
    if(p->kind==BOLT_FIRE){p->kind=BOLT_IMPACT;p->age=0;p->vx=p->vz=0;}else p->active=0;
    break;
   }
   if(p->active==2){
    /* Blocking checks the direction to the source, opposite the velocity. */
    if(playerHealth>0&&distanceSq(x,z,px,pz)<90*90){damageHero(p->damage,-p->vx,-p->vz);p->active=0;}
    continue;
   }
   if(p->lastEnemy>=0&&distanceSq(x,z,enemies[p->lastEnemy].x,enemies[p->lastEnemy].z)>=90*90)p->lastEnemy=-1;
   int nearest=-1,best=90*90;
   for(int j=0;j<count;j++){
    int index=candidates[j];if(index==p->lastEnemy||enemies[index].health<=0)continue;
    int d=distanceSq(x,z,enemies[index].x,enemies[index].z);if(d<best){best=d;nearest=index;}
   }
   if(nearest>=0){projectileHit(p,nearest);if(onlyTarget>=0)p->active=0;}
  }
 }
}
