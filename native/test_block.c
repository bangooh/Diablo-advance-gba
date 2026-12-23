#include <assert.h>
#include <stdio.h>
#define HOST_TEST
#define OPEN_ARENA_TEST
#include "main.c"

static void fixture(void)
{
 reset();
 px=pz=40*256+128;
 fx=px*256;fz=pz*256;
 playerClass=0;
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
}

static void openSkillPage(void)
{
 update(0,8);update(0,0);update(0,4);update(0,0);update(0,4);update(0,0);
 if(magicCursor<SHIELD_LOADOUT_SLOT){update(0,32);update(0,0);}
}

static void selectFrenzy(void)
{
 openSkillPage();update(0,128);update(0,0);update(0,1);update(0,0);
 assert(!magicMenu&&magicSelected==FRENZY_SLOT);
}

static void toggleShield(void)
{
 openSkillPage();
 if(magicCursor==FRENZY_SLOT){update(0,64);update(0,0);}
 assert(magicCursor==SHIELD_LOADOUT_SLOT);
 update(0,1);update(0,0);assert(magicMenu);
 update(0,2);update(0,0);assert(!magicMenu);update(0,2);update(0,0);
}

static void castAtHero(int fromZ,int damage)
{
 assert(enemyTestCast(px,pz+fromZ,px,pz,damage));
 for(int tick=0;tick<8&&magicBolts[0].spell;tick++)magicTick();
 assert(!magicBolts[0].spell);
}

int main(void)
{
 fixture();assert(shieldEquipped);
 update(0,1);assert(attackActive);
 /* These seeds give 49 and 50 as the next percent roll. */
 rng=42;damageHero(8,0,192);
 assert(playerHealth==70&&blockImpact&&attackActive&&magicMana==300*64);
 rng=140;damageHero(8,0,192);assert(playerHealth==62);
 rng=42;castAtHero(256,9);assert(playerHealth==62);
 rng=42;castAtHero(-256,9);assert(playerHealth==53);
 rng=42;damageHero(8,0,0);assert(playerHealth==45);

 fixture();toggleShield();assert(!shieldEquipped&&magicSelected==0);
 rng=42;damageHero(8,0,192);assert(playerHealth==62&&!blockImpact);
 toggleShield();assert(shieldEquipped);
 update(0,4);rng=42;damageHero(8,0,192);assert(playerClass==1&&playerHealth==54&&!blockImpact);

 fixture();selectFrenzy();update(0,2);
 assert(shieldEquipped&&frenzyTime==15*16384&&playerHealth==35&&magicMana==300*64);
 update(1000,2);assert(playerHealth==35&&frenzyTime==15*16384-1000);
 rng=42;castAtHero(256,9);assert(playerHealth==35&&blockImpact);
 update(2999,3);assert(!attackHit&&attackTime==4498);
 update(1,1);assert(attackHit&&attackTime==4500);
 update(3999,0);assert(attackActive&&attackTime==10498);
 update(1,0);assert(!attackActive);
 toggleShield();assert(!shieldEquipped&&magicSelected==FRENZY_SLOT&&frenzyTime>0);
 playerHealth=PLAYER_MAX_HP;
 update(0,2);assert(playerHealth==35&&frenzyTime==15*16384);
 for(int i=0;i<59;i++)update(4096,0);
 update(3096,0);assert(frenzyTime==1000);
 update(2000,1);assert(frenzyTime==0&&attackTime==2500&&!attackHit);
 update(2000,0);assert(attackHit&&attackTime==4500);
 update(6000,0);assert(!attackActive);
 update(2250,1);assert(!attackHit&&attackTime==2250);

 fixture();selectFrenzy();playerHealth=35;
 update(0,2);assert(!frenzyTime&&playerHealth==35&&magicMessage==5);
 fixture();selectFrenzy();update(0,2);update(0,4);
 assert(playerClass==1&&magicSelected==0&&!frenzyTime);

 fixture();
 update(0,8);update(0,0);update(0,4);update(0,0);update(0,4);update(0,0);update(0,64);update(0,0);update(0,1);
 assert(blockCasterTest&&magicMenu);
 update(0,2);assert(!magicMenu);
 enemies[0]=(Enemy){.x=px,.z=pz+600,.health=800,.type=SKELETON_CAPTAIN_TYPE};
 decide(0);assert(enemies[0].state==ATTACK);
 monsterStrike(&enemies[0]);assert(magicBolts[0].owner);
 puts("PASS passive 50% shield roll at the 49/50 boundary, front-only and class-appropriate block, and Frenzy with or without a shield");
}
