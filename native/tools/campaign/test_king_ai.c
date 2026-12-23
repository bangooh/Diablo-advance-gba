#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#define MONSTER_COUNT 80
#include "../../campaign/monster_roster.h"
enum{STAND,WALK,ATTACK,HIT,DEATH,SPECIAL};
typedef struct{unsigned count;} Anim;
typedef struct{Anim anim[6];} Type;
typedef struct{int x,z,health,maxHealth;unsigned type,delayed,heading,fear,healTries,wait,state,corpse;} Enemy;
static Enemy enemies[80];static Type monsterTypes[97];static int sine[256],blocked,occupiedFlag;static unsigned rolls[16],cursor;
static unsigned randomN(unsigned n){return rolls[cursor++%16]%n;}
static int absi(int x){return abs(x);}static int direction(int x,int z){return 0;}
static int clearShot(int a,int b,int c,int d){return !blocked;}
static int occupied(int a,int b,int c){return occupiedFlag;}
static int terrainPath(int a,int b,int c,int d,int r){return !blocked;}
static int startWalk(int i,int heading){if(occupiedFlag)return 0;enemies[i].heading=heading;enemies[i].state=WALK;return 1;}
static void state(Enemy*m,int s){m->state=s;}
static int distanceSq(int x,int z,int a,int b){return (x-a)*(x-a)+(z-b)*(z-b);}
static int campaignHP(unsigned kind){return 1000;}
#include "../../campaign/king_ai.inc"
static void reset(void){for(unsigned i=0;i<80;i++)enemies[i]=(Enemy){0};enemies[79]=(Enemy){.type=54,.health=1000,.x=1024,.z=1024};for(unsigned i=0;i<16;i++)rolls[i]=0;rolls[1]=1;cursor=blocked=occupiedFlag=0;sine[64]=256;monsterTypes[54].anim[SPECIAL].count=16;}
int main(void){
 reset();assert(campaignKingDecision(79,1024,2048));assert(enemies[0].health==1000&&enemies[0].type==CAMPAIGN_MONSTER_BURNING_DEAD_10&&enemies[0].z==1280&&enemies[0].wait==17);assert(enemies[79].state==SPECIAL);
 reset();occupiedFlag=1;campaignKingDecision(79,1024,2048);assert(!enemies[0].health);
 reset();blocked=1;campaignKingDecision(79,1024,2048);assert(!enemies[0].health&&enemies[79].state==STAND);
 reset();for(unsigned i=0;i<79;i++)enemies[i].health=1;campaignKingDecision(79,1024,2048);for(unsigned i=0;i<79;i++)assert(enemies[i].health==1);
 reset();rolls[1]=0;campaignKingDecision(79,1024,2048);assert(enemies[79].state==WALK&&enemies[79].fear);
 reset();rolls[0]=10;campaignKingDecision(79,1024,1200);assert(enemies[79].state==ATTACK);
 puts("PASS native King summon pool, blocked rays/occupied cells, full actor pool, circling and melee decisions");
}
