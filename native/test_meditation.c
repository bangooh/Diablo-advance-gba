#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#define OPEN_ARENA_TEST
#include "main.c"

static u16 rendered[240*160/2], expected[240*160/2];

static void fixture(int cls,int mana)
{
 reset();playerClass=cls;magicMana=mana;
 px=pz=40*256+128;fx=px*256;fz=pz*256;
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
}
static void press(int key){update(0,key);update(0,0);}
static void selectMeditation(void)
{
 press(8);press(4);press(4);press(32);
 for(int n=0;n<3;n++)press(128);
 assert(magicCursor==MEDITATION_SLOT);
 press(1);
}
static void run(unsigned ticks)
{
 while(ticks){unsigned dt=ticks>3311?3311:ticks;update(dt,0);ticks-=dt;}
}
static void verifyIdleAnimation(void)
{
 unsigned remaining=meditationTime;
 for(int facing=0;facing<8;facing++){
  heading=(facing*32)&255;
  for(int frame=0;frame<8;frame++){
   logicTicks=frame*4;
   memset(rendered,0,sizeof rendered);
   memset(expected,0,sizeof expected);
   meditationTime=remaining;fb=rendered;drawPlayer(1);drawPlayer(0);
   meditationTime=0;fb=expected;drawPlayer(1);drawPlayer(0);
   assert(!memcmp(rendered,expected,sizeof rendered));
  }
 }
 heading=0;logicTicks=0;meditationTime=remaining;
}
static void verifyDust(void)
{
 unsigned remaining=meditationTime;
 memset(rendered,0,sizeof rendered);
 memset(expected,0,sizeof expected);
 fb=rendered;drawMeditationDust(0);drawMeditationDust(1);
 assert(memcmp(rendered,expected,sizeof rendered));
 int torso=0,head=0,feet=0;
 for(int y=0;y<VIEW_HEIGHT;y++)for(int x=90;x<150;x+=2){
  if(!rendered[y*120+x/2])continue;
  head|=y<=48;torso|=y>=54&&y<=76;feet|=y>=87;
 }
 assert(head&&torso&&feet);
 meditationTime-=8192;
 fb=expected;drawMeditationDust(0);drawMeditationDust(1);
 assert(memcmp(rendered,expected,sizeof rendered));
 meditationTime=0;
 memset(expected,0,sizeof expected);
 memset(rendered,0,sizeof rendered);
 drawMeditationDust(0);drawMeditationDust(1);
 assert(!memcmp(rendered,expected,sizeof rendered));
 meditationTime=remaining;
}
int main(void)
{
 for(int d=1;d<4096;d++)recip[d]=65536/d;
 fixture(2,0);selectMeditation();assert(magicSelected==MEDITATION_SLOT);
 press(2);assert(meditationTime==150*16384&&!attackActive&&!magicMana);
 verifyIdleAnimation();
 verifyDust();
 const int x=px,z=pz;
 run(8192);assert(magicMana==64&&px==x&&pz==z&&!yaw&&!moving&&!attackActive);
 run(MEDITATION_TIME-8192-1);assert(meditationTime==1&&magicMana==PLAYER_MAX_MANA-1);
 run(1);assert(!meditationTime&&magicMana==PLAYER_MAX_MANA);
 update(1024,64);assert(pz>z);

 fixture(2,0);magicSelected=MEDITATION_SLOT;
 update(0,2);update(1024,2);assert(meditationTime==MEDITATION_TIME-1024);
 update(0,0);assert(meditationTime);
 press(2);assert(!meditationTime&&!attackActive);
 press(2);assert(meditationTime);
 press(1);assert(!meditationTime&&!attackActive);
 press(2);run(16384);int partial=magicMana;
 update(1024,64);assert(!meditationTime&&pz>z&&magicMana==partial);
 fixture(2,0);magicSelected=MEDITATION_SLOT;press(2);press(256);
 assert(!meditationTime);

 fixture(2,295*64);magicSelected=MEDITATION_SLOT;press(2);
 run(5*16384/2-1);assert(magicMana==PLAYER_MAX_MANA-1&&meditationTime);
 run(1);assert(magicMana==PLAYER_MAX_MANA&&!meditationTime);
 press(2);assert(!meditationTime&&magicMessage==9);

 fixture(2,0);magicSelected=MEDITATION_SLOT;press(2);run(2*16384);
 assert(magicMana==4*64);
 damageHero(5,0,256);
 assert(!meditationTime&&playerHealth==65&&magicMana==4*64);
 run(MEDITATION_TIME);assert(magicMana==4*64);

 fixture(2,100*64);magicSelected=MEDITATION_SLOT;press(2);magicShield=1;
 damageHero(5,0,256);
 assert(!meditationTime&&playerHealth==70&&magicMana==95*64);
 fixture(2,0);magicSelected=MEDITATION_SLOT;press(2);
 assert(enemyTestCast(px,pz+256,px,pz,5));
 run(4096);assert(!meditationTime&&playerHealth==65);

 fixture(0,0);selectMeditation();assert(magicSelected==0&&magicMessage==8&&!meditationTime);
 fixture(2,0);magicSelected=MEDITATION_SLOT;press(2);press(12);assert(!meditationTime);
 puts("PASS Meditation: idle frames, original v0.60 dust spiral, exact 150-second refill, full-mana completion and cancellation");
}
