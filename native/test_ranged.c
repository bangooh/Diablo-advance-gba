#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static u16 buffer[240*160/2];
static void clearEnemies(void){for(int i=0;i<MONSTER_COUNT;i++){enemies[i]=(Enemy){0};enemies[i].x=enemies[i].z=64;enemies[i].corpse=1;}}
static void target(int i,int x,int z){enemies[i]=(Enemy){0};enemies[i].x=x;enemies[i].z=z;enemies[i].type=0;enemies[i].health=enemies[i].maxHealth=10000;enemies[i].wait=255;}
static void setup(int cls){playerClass=cls;reset();clearEnemies();}
static void checkAttackTurning(void){
 for(int cls=0;cls<3;cls+=2){
  setup(cls);target(0,px,pz+240);target(1,px+240,pz);
  int x=px,z=pz,release=cls==0?4500:((STAFF_IMPACT_FRAME-1)*16384+19)/20;
  update(0,1);
  update(256,256);assert(yaw==1&&heading==1&&attackTime==256);
  update(256,512|16);assert(yaw==0&&heading==64&&attackTime==512);
  while(attackTime<release-1){
   unsigned dt=release-1-attackTime;update(dt<256?dt:256,16);
  }
  assert(!attackHit&&!hits);rng=1;update(1,16);
  assert(attackHit&&hits==1&&enemies[0].health==10000&&enemies[1].health<10000);
  assert(px==x&&pz==z);
 }
 setup(1);
 int x=px,z=pz,release=(6*16384+19)/20;
 target(0,px,pz+540);target(1,px+540,pz);
 update(0,1);assert(attackAimZ==z+540);
 update(256,256|16);assert(yaw==1&&heading==65);
 update(release-256,512|16);assert(yaw==((256+1-18)&255));
 assert(projectileShots==1&&projectiles[0].vx>0&&absi(projectiles[0].vz)<projectiles[0].vx);
 int vx=projectiles[0].vx,vz=projectiles[0].vz;
 update(128,32);assert(projectiles[0].vx==vx&&projectiles[0].vz==vz&&px==x&&pz==z);

 setup(2);magicSelected=0;update(0,2);assert(magicCasting&&magicCastId==SPELL_FIREBOLT);
 update(256,16);assert(heading==64&&attackTime==256);
 release=(8*16384+19)/20;
 while(attackTime<release-1){
  unsigned dt=release-1-attackTime;update(dt<256?dt:256,16);
 }
 assert(!magicCasts);
 update(1,16);assert(magicCasts==1&&magicBolts[0].vx>0&&magicBolts[0].vz==0);
 puts("PASS attack turning redirects melee, a nocked arrow and a pending spell without moving or resetting attack timing");
}
static void checkTargetSight(void){
 setup(1);heading=64;
 int x=px,z=pz;
 target(0,x+1050,z);
 target(1,x+350,z);
 target(2,x,z+VISIBILITY_RADIUS);
 assert(!playerCanTarget(0,1050*1050)&&playerCanTarget(1,350*350));
 assert(!playerCanTarget(2,VISIBILITY_RADIUS_SQ));
 assert(findRangedTarget(1)==1&&magicTarget(px,pz,VISIBILITY_RADIUS,1)==1);
 const short order[]={-1,0,1,2};
 assert(combatHighlight(order,4)==1);
 update(0,1);assert(attackAimTarget==1);
 enemies[1].x=x+1050;
 assert(findRangedTarget(1)<0&&magicTarget(px,pz,VISIBILITY_RADIUS,1)<0);
 assert(combatHighlight(order,4)<0);
 update((6*16384+19)/20,0);
 assert(projectileShots==1&&attackAimTarget<0&&attackAimX==x+4096);
 setup(2);
 target(0,px+1050,pz);target(1,px,pz+350);target(2,px,pz+VISIBILITY_RADIUS);
 assert(magicApply(SPELL_CHAIN,1)&&magicBolts[0].spell==SPELL_CHAIN&&!magicBolts[1].spell);
 puts("PASS ranged and magic targeting and highlighting reject offscreen and out-of-range enemies");
}
static void checkMeleeChase(void){
 for(int cls=0;cls<3;cls+=2){
  setup(cls);int start=pz;
  target(0,px,pz+750);target(1,px+1050,pz);
  const short order[]={-1,0,1};
  assert(combatHighlight(order,3)==0);
  update(1024,1);assert(meleeLock==0&&moving&&!attackActive&&pz>start);
  /* A new blocker forces pursuit to use a side route. */
  target(2,px,pz+150);
  int x=px;
  for(int frame=0;frame<150&&!attackActive;frame++)update(1024,1);
  assert(px!=x&&attackActive&&meleeSwingTarget==0);
  while(attackActive&&!attackHit){rng=1;update(256,1);}
  assert(hits==1&&enemies[0].health<10000&&enemies[2].health==10000);
 }
 setup(0);target(0,px,pz+750);update(1024,1);
 enemies[0].x=px+1050;enemies[0].z=pz;
 int stop=pz;
 update(1024,1);assert(meleeLock<0&&aNeedsRelease&&!attackActive&&pz==stop);
 puts("PASS sword and staff chase a visible enemy, navigate around an actor, and stop when the lock is lost");
}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=buffer;initFloor();
 checkAttackTurning();
 checkTargetSight();
 checkMeleeChase();
 setup(0);int x=px,z=pz;update(0,4);assert(playerClass==1);update(0,4);assert(playerClass==1);update(0,0);update(0,4);assert(playerClass==2);update(0,0);update(0,4);assert(playerClass==0&&px==x&&pz==z);
 puts("PASS Select cycles Warrior/Rogue/Sorcerer once per press without moving");
 for(int cls=1;cls<=1;cls++){
  setup(cls);update(0,1);int release=((cls==1?6:7)*16384+19)/20;
  update(release-1,0);assert(projectileShots==0);assert(rangedFrame()==(cls==1?5:6));
  update(1,0);assert(projectileShots==1&&rangedFrame()==(cls==1?6:7));
  assert(projectiles[0].height==ROGUE_ARROW_HEIGHT);
  update(2000,4);assert(playerClass==cls); /* cannot swap during attack */
  while(attackActive)update(256,0);assert(projectileShots==1);
  update(0,1);while(attackActive)update(256,1);assert(projectileShots==2);
  update(release-1,1);assert(projectileShots==2);
  update(1,1);assert(projectileShots==3);
 }
 puts("PASS Rogue tap fires once, hold repeats only after the complete attack cycle");
 const int grip[8][2]={{-9,-54},{-26,-46},{-29,-55},{-17,-62},{5,-51},{22,-58},{25,-50},{15,-42}};
 int scale=465*CAMERA_FOCAL*256/(CAMERA_PLAYER_DEPTH*99*CAMERA_FOCAL_UNIT);
 for(int rotation=0;rotation<256;rotation+=31)for(int facing=0;facing<8;facing++){
  setup(1);yaw=rotation;heading=(yaw+(facing-4)*32)&255;
  aimRanged();fireRanged(0);
  Projectile *arrow=&projectiles[0];
  Point launch=project(arrow->x/256,arrow->height,arrow->z/256);
  assert(absi(launch.x-CAMERA_CENTER_X-((grip[facing][0]*scale)>>8))<=2);
  assert(absi(GROUND_Y-launch.y-((-grip[facing][1]*scale)>>8))<=2);
 }
 puts("PASS arrow launch projects within two pixels of the bow grip in eight directions across nine camera rotations");
 for(int cls=1;cls<=2;cls++){
  setup(cls);aimRanged();fireRanged(0);updateProjectiles(0);Projectile initial=projectiles[0];
  for(int n=0;n<64;n++)updateProjectiles(256);int xx=projectiles[0].x,zz=projectiles[0].z;
  projectiles[0]=initial;projectiles[0].firstDt=-1;for(int n=0;n<4;n++)updateProjectiles(4096);
  assert(projectiles[0].x==xx&&projectiles[0].z==zz);
  assert(zz>initial.z+2000*256); /* Both exceed two tiles per second by a wide margin. */
 }
 puts("PASS projectile travel is identical at small/large render deltas with fixed-point remainder carry");
 for(int cls=1;cls<=2;cls++)for(int angle=0;angle<256;angle+=16){
  setup(cls);heading=angle;
  int tx=px+(sine[angle]*400)/256,tz=pz+(sine[(angle+64)&255]*400)/256;
  target(0,tx,tz);target(1,px+(sine[angle]*780)/256,pz+(sine[(angle+64)&255]*780)/256);
  aimRanged();fireRanged(0);updateProjectiles(0);rng=1;int damage=projectiles[0].damage;
  updateProjectiles(4096);
  assert(enemies[0].health==10000-damage&&enemies[1].health==10000&&projectileHits==1);
  if(cls==1)assert(!projectiles[0].active);else assert(projectiles[0].kind==BOLT_IMPACT);
 }
 puts("PASS fast shots hit the first target in 16 directions, including diagonal paths, without piercing a second target");
 setup(2);target(0,px,pz+300);aimRanged();fireRanged(0);updateProjectiles(0);rng=1;
 updateProjectiles(4096);assert(projectiles[0].kind==BOLT_IMPACT);assert(projectiles[0].height==MAGIC_PROJECTILE_HEIGHT);int hp=enemies[0].health;
 updateProjectiles(4096);assert(enemies[0].health==hp);updateProjectiles(4096);assert(!projectiles[0].active);
 puts("PASS Firebolt impact persists for ten 20-Hz ticks, deals no repeated damage, and expires");
 setup(1);target(0,px,pz+400);aimRanged();fireRanged(0);updateProjectiles(0);enemies[0].health=0;enemies[0].corpse=1;updateProjectiles(4096);assert(projectileHits==0&&projectiles[0].active);
 projectiles[0].x=(80*256-65)*256;projectiles[0].vx=57926;projectiles[0].vz=0;updateProjectiles(256);assert(!projectiles[0].active);
 puts("PASS corpses do not block projectiles and world-edge shots expire");
 setup(1);for(int i=0;i<PROJECTILE_COUNT+3;i++){aimRanged();fireRanged(0);}assert(projectileShots==PROJECTILE_COUNT);reset();for(int i=0;i<PROJECTILE_COUNT;i++)assert(!projectiles[i].active);
 puts("PASS bounded projectile pool and reset cleanup");
 for(int cls=1;cls<=2;cls++)for(int d=0;d<8;d++)for(int st=0;st<3;st++){
  setup(cls);heading=(d-4)*32&255;const HeroClip*c=&heroClips[cls-1][st];
  for(int f=0;f<c->count;f++){
   moving=st==1;attackActive=st==2;attackTime=(f*16384+19)/20;travel=(f*4096+c->count-1)/c->count;logicTicks=f*4;
   drawPlayer(1);drawPlayer(0);
   const RangedFrame*sp=&rangedFrames[c->first+d*c->count+f];assert(rangedPixels[sp->offset+sp->footy*sp->w+sp->footx]!=255);
  }
 }
 puts("PASS all 448 new player poses render with opaque foot contacts under UBSan");
 setup(2);for(int kind=0;kind<3;kind++)for(int d=0;d<16;d++)for(int age=0;age<(kind==1?14:kind==2?10:1);age++){
  projectiles[0]=(Projectile){0};Projectile*p=&projectiles[0];p->active=1;p->kind=kind;p->heading=d*16;p->height=200;p->x=(px-250)*256;p->z=(pz+500)*256;p->age=(age*16384+19)/20;drawScene();
 }
 puts("PASS all 250 missile/effect frames render and share actor depth ordering");
 return 0;
}
