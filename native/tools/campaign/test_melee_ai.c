#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#include "../../campaign/monster_roster.h"
enum{STAND,WALK,ATTACK,HIT,DEATH,SPECIAL,CAMPAIGN_AI_GOATMC=6,CAMPAIGN_AI_FAT=12};
typedef struct{int count;} Anim;
typedef struct{unsigned ai;Anim anim[6];} Type;
typedef struct{int x,z,fromX,fromZ,toX,toZ,health,maxHealth;unsigned type,state,heading,delayed,rally,fear,healTries,wait;} Enemy;
static Enemy enemies[1];static Type monsterTypes[105];static int sine[256],blocked,occupiedFlag,walks;static unsigned rolls[16],cursor;
static unsigned randomN(unsigned n){return rolls[cursor++%16]%n;}
static int absi(int x){return abs(x);}static int direction(int x,int z){return 0;}
static int clearShot(int a,int b,int c,int d){return !blocked;}
static int occupied(int a,int b,int c){return occupiedFlag;}
static int terrainPath(int a,int b,int c,int d,int r){return !blocked;}
static int startWalk(int i,int dir){if(blocked||occupiedFlag)return 0;walks++;enemies[i].heading=dir;enemies[i].state=WALK;return 1;}
static void state(Enemy*m,int s){m->state=s;}
static int distanceSq(int x,int z,int a,int b){return (x-a)*(x-a)+(z-b)*(z-b);}
#include "../../campaign/melee_ai.inc"
static void reset(unsigned ai){enemies[0]=(Enemy){.type=6,.health=1000,.maxHealth=1000};monsterTypes[6].ai=ai;monsterTypes[6].anim[SPECIAL].count=10;for(unsigned i=0;i<16;i++)rolls[i]=99;cursor=blocked=occupiedFlag=walks=0;}
int main(void){
 reset(CAMPAIGN_AI_FAT);rolls[0]=0;campaignMeleeDecision(0,0,768);assert(!walks);enemies[0].rally=20;cursor=0;campaignMeleeDecision(0,0,768);assert(walks==1&&enemies[0].delayed);
 reset(CAMPAIGN_AI_FAT);rolls[0]=15;campaignMeleeDecision(0,0,128);assert(enemies[0].state==SPECIAL);
 reset(CAMPAIGN_AI_FAT);rolls[0]=0;campaignMeleeDecision(0,0,128);assert(enemies[0].state==ATTACK);
 reset(CAMPAIGN_AI_GOATMC);rolls[0]=0;rolls[1]=1;enemies[0].health=400;campaignMeleeDecision(0,0,128);assert(enemies[0].state==SPECIAL);
 reset(CAMPAIGN_AI_GOATMC);rolls[0]=0;rolls[1]=0;rolls[2]=0;campaignMeleeDecision(0,0,1024);assert(enemies[0].state==WALK&&enemies[0].fear&&enemies[0].delayed);
 reset(CAMPAIGN_AI_GOATMC);rolls[1]=0;occupiedFlag=1;campaignMeleeDecision(0,0,1024);assert(enemies[0].state==STAND&&enemies[0].wait>=10);
 reset(CAMPAIGN_AI_GOATMC);blocked=1;campaignMeleeDecision(0,0,128);assert(enemies[0].state==STAND&&!walks);
 reset(CAMPAIGN_AI_GOATMC);enemies[0].fear=1;enemies[0].healTries=8;rolls[0]=0;enemies[0].rally=21;campaignMeleeDecision(0,0,1024);assert(!enemies[0].fear&&walks);
 reset(0);assert(!campaignMeleeDecision(0,0,128));
 puts("PASS Fat idle/continuation/special, Goat injured pose/circling/blocked paths, unrelated family fallback");
}
