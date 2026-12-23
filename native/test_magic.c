#include <stdio.h>
#include <assert.h>
#include <string.h>
#define HOST_TEST
#define OPEN_ARENA_TEST
#include "main.c"
static u16 image[240*160/2];
static void fixture(void){reset();px=pz=40*256+128;fx=px*256;fz=pz*256;yaw=heading=0;playerClass=2;playerHealth=70;magicMana=300*64;for(int i=0;i<MONSTER_COUNT;i++){enemies[i]=(Enemy){0};enemies[i].corpse=1;}floorCached=0;}
static void target(int i,int dx,int dz,int type){Enemy*m=&enemies[i];*m=(Enemy){.x=px+dx,.z=pz+dz,.health=30000,.maxHealth=30000,.type=type,.wait=255};}
static unsigned cast(int selected){magicSelected=selected;unsigned old=magicCasts;if(!magicBegin())return 0;attackTime=8192;magicRelease();magicCasting=attackActive=0;return magicCasts-old;}
static void testEffectPerspective(void){
 static u16 expected[240*160/2];
 const int depths[]={-160,0,384,896};
 fixture();actorDepth=terrainVisible=magicTicks=0;
 for(unsigned i=0;i<sizeof depths/sizeof *depths;i++){
  int z=pz+depths[i];
  const MagicFrame*f=&magicFrames[magicClips[ART_FIREWAL2].first+6];
  Point p=project(px,0,z);
  int scale=49*CAMERA_FOCAL*256/(10*CAMERA_FOCAL_UNIT*p.d);
  magicEffects[0]=(MagicEffect){.spell=SPELL_FIREWALL,.x=px,.z=z,.age=17,.ticks=40};
  memset(image,254,sizeof image);memset(expected,254,sizeof expected);
  fb=image;drawMagic(MAGIC_BOLTS);
  fb=expected;blitMagic(f,p.x-((f->ax*scale)>>8),p.y-((f->ay*scale)>>8),
   (f->w*scale)>>8,(f->h*scale)>>8,0);
  assert(!memcmp(image,expected,sizeof image));

  const RangedFrame*impact=&rangedFrames[IMPACT_FIRST+5];
  p=project(px,MAGIC_PROJECTILE_HEIGHT,z);
  scale=49*CAMERA_FOCAL*256/(10*CAMERA_FOCAL_UNIT*p.d);
  magicEffects[0]=(MagicEffect){.spell=SPELL_FIREBOLT,.x=px,.z=z,.ticks=5};
  memset(image,254,sizeof image);memset(expected,254,sizeof expected);
  fb=image;drawMagic(MAGIC_BOLTS);
  fb=expected;blitBounded(rangedPixels+impact->offset,impact->w,impact->h,
   p.x-((impact->ax*scale)>>8),p.y-((impact->ay*scale)>>8),
   (impact->w*scale)>>8,(impact->h*scale)>>8,0,0,rangedBounds+impact->bounds);
  assert(!memcmp(image,expected,sizeof image));
 }
 fb=image;
 puts("PASS Fire Wall and Firebolt impact use the same original scale with their original anchors at four depths");
}
static void testElectricTrail(void){
 static u16 expected[240*160/2];
 fixture();
 assert(magicBolt(SPELL_CHARGED,1,1,px,pz,px,pz+600,50));
 MagicBolt*b=&magicBolts[0];
 int startX=b->x,startZ=b->z;
 magicTick();int firstX=b->x,firstZ=b->z;
 magicTick();int secondX=b->x,secondZ=b->z;
 magicTick();
 assert(b->trailX[0]==firstX&&b->trailZ[0]==firstZ&&b->trailX[1]==startX&&b->trailZ[1]==startZ);
 magicRemainder=8192;
 int x,z;
 magicBoltTrailPosition(b,1,&x,&z);
 assert(x==((firstX+secondX)>>9)&&z==((firstZ+secondZ)>>9));
 magicBoltTrailPosition(b,2,&x,&z);
 assert(x==((startX+firstX)>>9)&&z==((startZ+firstZ)>>9));

 fixture();
 assert(magicBolt(SPELL_LIGHTNING,1,1,px-120,pz,px-120,pz+800,50));
 magicTick();magicTick();magicRemainder=10000;
 b=&magicBolts[0];
 int tailX1,tailZ1,tailX2,tailZ2;
 assert(magicView(0,&x,&z)==SPELL_LIGHTNING);
 magicBoltTrailPosition(b,1,&tailX1,&tailZ1);
 magicBoltTrailPosition(b,2,&tailX2,&tailZ2);
 assert(x==tailX1&&x==tailX2&&tailZ2<tailZ1&&tailZ1<z);
 memset(image,2,sizeof image);memset(expected,2,sizeof expected);
 fb=image;terrainVisible=actorDepth=0;drawMagic(0);
 fb=expected;magicArt(ART_LGHNING,b->age&7,0,x,0,z,0);
 assert(!memcmp(image,expected,sizeof image));
 magicArt(ART_LGHNING,(b->age+6)&7,0,tailX2,0,tailZ2,6);
 magicArt(ART_LGHNING,(b->age+7)&7,0,tailX1,0,tailZ1,3);
 assert(memcmp(image,expected,sizeof image));
 memset(image,2,sizeof image);memset(expected,2,sizeof expected);
 for(int n=0;n<VIEW_HEIGHT*240;n++)sceneDepth[n]=1;
 terrainVisible=1;setActorDepth(project(x,0,z).d);
 int headDepth=actorDepth,headNumerator=actorDepthNumerator;
 fb=image;drawMagic(0);
 assert(!memcmp(image,expected,sizeof image));
 assert(actorDepth==headDepth&&actorDepthNumerator==headNumerator);
 actorDepth=terrainVisible=0;
 puts("PASS charged history, no lightning afterimages, wall occlusion and original actor depth");
}
static void testSpellPacing(void){
 fixture();
 assert(magicBolt(SPELL_LIGHTNING,1,1,px,pz,px,pz+640,100));
 assert(magicBolt(SPELL_CHAIN,1,1,px,pz,px,pz+640,100));
 assert(magicBolt(SPELL_FIREBOLT,1,1,px,pz,px,pz+640,100));
 assert(magicBolts[0].vz==226&&magicBolts[1].vz==226&&magicBolts[2].vz==88);
 magicTick();
 assert(magicBolts[0].z==(pz+226)*256&&magicBolts[1].z==(pz+226)*256);

 fixture();target(0,0,256,1);target(1,0,2048,1);target(2,0,2049,1);rng=1;
 assert(magicApply(SPELL_NOVA,1));
 magicTick();assert(!(magicNovas[0].hit[0]&1));
 magicTick();assert(magicNovas[0].hit[0]&1);
 int hp=enemies[0].health;
 for(int n=2;n<MAGIC_NOVA_TICKS;n++)magicTick();
 assert((magicNovas[0].hit[0]&7)==3&&enemies[0].health==hp);
 magicTick();assert(!magicNovas[0].age);

 fixture();target(0,0,256,1);
 assert(magicApply(SPELL_FLASH,1));
 hp=enemies[0].health;assert(hp<30000);
 for(int n=0;n<MAGIC_FLASH_TICKS-1;n++)magicTick();
 assert(magicEffects[0].spell==SPELL_FLASH&&magicEffects[0].age*2/3==18&&enemies[0].health==hp);
 magicTick();
 assert(!magicEffects[0].spell&&enemies[0].health==hp);
 puts("PASS slower bolt travel, half-speed Nova with unchanged reach and single hits, and extended Flash with one damage event");
}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=image;initFloor();
 testEffectPerspective();
 testElectricTrail();
 testSpellPacing();
 assert(project(px,MAGIC_PROJECTILE_HEIGHT,pz).y-project(px,240,pz).y==5);
 assert(project(px,MAGIC_LOW_PROJECTILE_HEIGHT,pz).y-project(px,180,pz).y==4);
 puts("PASS airborne spell origins are 4–5 pixels lower at the player");
 assert(sizeof magicList==27);int success=0,restricted=0;
 for(int n=0;n<27;n++){
  fixture();target(0,0,640,1);target(1,400,512,3);playerHealth=40;int s=magicList[n],before=magicMana;
  if(s==SPELL_TOWN||s==SPELL_RESURRECT||s==SPELL_HEAL_OTHER){assert(!cast(n));assert(magicMana==before);restricted++;continue;}
  assert(cast(n));assert(magicMana==before-magicCost(s,1,2));success++;
  drawScene();for(int t=0;t<220;t++){magicTick();if(!(t%7))drawScene();}
 }
 printf("PASS all %d solo spells cast and render; %d unavailable world/support spells reject without consuming mana\n",success,restricted);assert(success==24&&restricted==3);
 fixture();magicMana=0;assert(!cast(0));assert(playerHealth==70);
 fixture();int before=magicMana;assert(!cast(6));assert(magicMana==before); /* no Stone target */
 fixture();magicMana=5*64;magicShield=2;assert(magicAbsorb(9)==1);assert(!magicShield&&!magicMana);
 fixture();magicShield=2;before=magicMana;assert(magicAbsorb(9)==0);assert(magicMana==before-6*64);
 puts("PASS resource checks, failed-cast rollback and native Mana Shield two-thirds damage");
 fixture();target(0,0,256,1);stoneTicks[0]=112;Enemy frozen=enemies[0];for(int i=0;i<10;i++)monstersTick();assert(!memcmp(&frozen,&enemies[0],sizeof frozen));for(int i=0;i<112;i++)magicTick();assert(!stoneTicks[0]);
 fixture();target(0,0,500,0);int hp=enemies[0].health;magicHit(0,10,SPELL_BLOOD_STAR);assert(enemies[0].health==hp);magicHit(0,10,SPELL_HOLY);assert(enemies[0].health==hp-640);
 target(1,256,500,1);hp=enemies[1].health;magicHit(1,10,SPELL_HOLY);assert(enemies[1].health==hp); /* Fallen is alive, not undead. */
 puts("PASS Stone freezes AI and expires; native magic immunity and undead-only Holy Bolt");
 fixture();target(0,0,640,1);rng=1;assert(cast(11));
 MagicEffect*guardian=&magicEffects[0];
 assert(guardian->spell==SPELL_GUARDIAN&&guardian->ticks==GUARDIAN_MIN_TICKS);
 int guardianShots=0;
 for(int age=1;age<GUARDIAN_MIN_TICKS;age++){
  magicTick();
  assert(guardian->spell==SPELL_GUARDIAN&&guardian->age==age);
  int shooting=age>=GUARDIAN_SUMMON_TICKS&&guardian->ticks>GUARDIAN_FADE_TICKS
   &&(age-GUARDIAN_SUMMON_TICKS)%GUARDIAN_FIRE_INTERVAL==0;
  assert((guardian->delay==3)==shooting);
  guardianShots+=shooting;
 }
 assert(guardianShots==5&&enemies[0].health<30000);
 magicTick();assert(!guardian->spell);
 puts("PASS level-one Guardian cast lasts 96 ticks, fires five times after summoning, fades and expires");
 fixture();assert(cast(11));guardian=&magicEffects[0];
 for(int i=0;i<60;i++)magicTick();
 assert(guardian->spell==SPELL_GUARDIAN&&guardian->delay==0);
 puts("PASS Guardian remains visible while waiting without a target");
 fixture();target(0,0,180,1);assert(magicApply(SPELL_GOLEM,1));int g=magicGolemTarget(enemies[0].x,enemies[0].z,9999999);assert(g>=0);int gHp=magicEffects[g].hp;enemies[0].x=magicEffects[g].x;enemies[0].z=magicEffects[g].z+10;magicEnemyStrike(0,5);assert(magicEffects[g].hp==gHp-5);assert(playerHealth==70);
 puts("PASS enemies can target and damage a Golem");

 fixture();for(int i=0;i<MAGIC_BOLTS;i++)assert(magicBolt(SPELL_FIREBALL,1,10,px,pz,px,pz+600,100));assert(!magicBolt(SPELL_FIREBALL,1,10,px,pz,px,pz+600,100));
 for(int i=0;i<250;i++)magicTick();for(int i=0;i<MAGIC_BOLTS;i++)assert(!magicBolts[i].spell);
 puts("PASS fixed projectile pools reject overflow and expire");
 fixture();magicAllies[0]=(MagicAlly){.x=px+512,.z=pz,.hp=0,.maxHp=70,.active=1};assert(magicApply(SPELL_RESURRECT,1));assert(magicAllies[0].hp==10&&magicAllies[0].mana==0);assert(magicApply(SPELL_HEAL_OTHER,1));assert(magicAllies[0].hp>10);
 puts("PASS support effect handlers work on an explicit ally fixture; solo ROM has no ally");
 fixture();magicSelected=0;assert(magicBegin());int mana=magicMana;magicMana=0;magicRelease();assert(!magicCasts);magicMana=mana;
 fixture();update(0,8);update(0,0);update(0,4);update(0,0);update(0,4);assert(magicMenu);update(0,0);update(0,128);assert(magicCursor==1);update(0,0);update(0,1);assert(!magicMenu&&magicSelected==1);assert(px==40*256+128);
 puts("PASS release revalidation and menu input do not leak into movement or attacks");
 /* Every source row is bounded, retains opaque-black values and fits its canvas. */
 unsigned black=0;for(unsigned n=0;n<sizeof magicFrames/sizeof*magicFrames;n++){const MagicFrame*f=&magicFrames[n];for(int y=0;y<f->h;y++){const MagicRow*r=&magicRows[f->row+y];int lo=r->bounds&255,hi=r->bounds>>8;assert(lo<=hi&&hi<=f->w);for(int x=lo;x<hi;x++)black+=magicPixels[r->offset+x-lo]==0;}}
 assert(black);printf("PASS %zu native frames preserve bounds and %u opaque black pixels\n",sizeof magicFrames/sizeof*magicFrames,black);
 fixture();update(0,2);for(int i=0;i<64;i++)update(256,0);MagicBolt small=magicBolts[0];unsigned ticks=magicTicks;
 fixture();update(0,2);for(int i=0;i<4;i++)update(4096,0);
 assert(magicCasts==1&&magicTicks==ticks&&magicBolts[0].x==small.x&&magicBolts[0].z==small.z&&magicBolts[0].age==small.age);
 puts("PASS cast release splits elapsed time: identical magic travel at 64 small versus 4 large updates");
 fixture();int effect=magicEffect(SPELL_FIREBOLT,0,0,px,pz+256,10);assert(effect>=0);for(int i=0;i<9;i++)magicTick();assert(magicEffects[effect].spell);magicTick();assert(!magicEffects[effect].spell);
 for(int fill=0;fill<=80;fill+=40){magicMana=300*64*fill/80;manaCached[0]=-1;fb=image;hud(0);for(int y=6;y<33;y++)for(int x=0;x<33;x++){int xx=x+174,shift=(xx&1)*8,at=y*33+x;unsigned expected=(panelPixels[y*120+(xx>>1)]>>shift)&255;if(manaMask[at]&&manaNativeY[y]<85-fill)expected=manaEmpty[at];assert((((u8*)image)[(106+y)*240+xx])==expected);}}
 puts("PASS native Firebolt impact expires; blue orb matches native empty art at 0/50/100 percent mana");
 puts("PASS UBSan magic integration");return 0;
}
