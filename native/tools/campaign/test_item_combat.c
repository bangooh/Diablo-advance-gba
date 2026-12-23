#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#define MONSTER_COUNT 80
#define PLAYER_MAX_HP 100
#define PLAYER_MAX_MANA 6400
enum {ZOMBIE,SKELETON,HIT};
typedef struct{int x,z,fromX,fromZ,toX,toZ,health,type;} Enemy;
typedef struct{unsigned level,reserved,drainFraction;} CampaignHero;
static Enemy enemies[80];static CampaignHero campaignHeroes[3];
static struct{unsigned ai;} monsterTypes[97];
static u8 campaignMonsterResist[97],campaignMonsterHellResist[97],campaignMonsterUndead[97];
static unsigned stoneTicks[80],campaignDifficulty,playerClass=2,logicTicks;
static int inTown;
static int playerHealth,magicMana,px,pz,sine[256],wall,damageObserved,kills;
static Inventory townInventory;static ItemEffects townEffects;
static int direction(int x,int z){return 0;}
static int occupied(int x,int z,int i){return wall;}
static int terrainPath(int x,int z,int nx,int nz,int radius){return !wall;}
static void state(Enemy*m,int s){}
static void hurtEnemy(int i,int damage){damageObserved=damage;enemies[i].health-=damage;if(enemies[i].health<=0)kills++;}
#include "../../campaign/item_combat.inc"
static void reset(void){
 townEffects=(ItemEffects){0};for(unsigned i=0;i<47;i++)townInventory.items[i].kind=ITEM_EMPTY;
 enemies[0]=(Enemy){.health=30000,.type=6,.z=256};playerHealth=20;magicMana=0;campaignHeroes[2]=(CampaignHero){.level=1};damageObserved=kills=wall=0;
 campaignMonsterResist[6]=campaignMonsterHellResist[6]=0;sine[64]=256;
}
int main(void){
 reset();campaignMonsterResist[6]=16;townWeaponHit(0,10,100,20);assert(damageObserved==55*64);
 reset();campaignMonsterResist[6]=2|4;townWeaponHit(0,10,100,20);assert(damageObserved==10*64);
 reset();campaignDifficulty=2;campaignMonsterHellResist[6]=32;townWeaponHit(0,10,0,100);assert(damageObserved==35*64);campaignDifficulty=0;
 reset();townEffects.life_steal=5;townEffects.mana_steal=3;townEffects.melee_element[0]=townEffects.melee_element[1]=100;
 townMeleeHit(0,10);assert(playerHealth==20&&campaignHeroes[2].reserved==32&&magicMana==19);assert(damageObserved==110*64);
 townMeleeHit(0,10);assert(playerHealth==21&&campaignHeroes[2].reserved==0&&magicMana==38);
 reset();townEffects.special_flags=ITEM_NOMANA;townEffects.mana_steal=100;townMeleeHit(0,10);assert(magicMana==0);magicMana=123;townItemTick();assert(!magicMana);
 reset();enemies[0].health=1;townEffects.life_steal=100;townMeleeHit(0,10);assert(kills==1&&playerHealth==30);
 reset();townKnockback(0,0,0);assert(enemies[0].z==512);wall=1;townKnockback(0,0,0);assert(enemies[0].z==512);
 reset();playerHealth=99;townEffects.life_steal=100;townMeleeHit(0,100);assert(playerHealth==100&&!campaignHeroes[2].reserved);
 reset();townEffects.special_flags=ITEM_DRAIN;for(int i=0;i<15;i++)townItemTick();assert(playerHealth==20);townItemTick();assert(playerHealth==19&&!campaignHeroes[2].drainFraction);inTown=1;for(int i=0;i<32;i++)townItemTick();assert(playerHealth==19);inTown=0;
 puts("PASS native 20Hz life drain and town pause; resistance/immunity, Hell resistance, physical-only fractional melee leech, no-mana, single kill, caps and blocked knockback");
}
