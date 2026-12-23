#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#define MONSTER_COUNT 3
#include "../../campaign/monster_roster.h"
enum{STAND,WALK,ATTACK,HIT,DEATH,SPECIAL,CAMPAIGN_AI_RHINO=14,CAMPAIGN_AI_SNAKE=18};
typedef struct{unsigned count,rate;} MonsterAnim;
typedef struct{unsigned ai;MonsterAnim anim[6];} MonsterType;
typedef struct{int x,z,fromX,fromZ,toX,toZ,health,maxHealth;unsigned type,state,heading,frame,clock,fear,rally,delayed,healTries,wait;} Enemy;
static Enemy enemies[3];static MonsterType monsterTypes[105];static unsigned rolls[32],cursor;static int blocked,prop,px,pz,playerHealth,impacts,walks;
static int absi(int x){return abs(x);}static int divi(int a,int b){return a/b;}static int direction(int x,int z){return 0;}
static int distanceSq(int a,int b,int c,int d){return (a-c)*(a-c)+(b-d)*(b-d);}
static unsigned randomN(unsigned n){return rolls[cursor++%32]%n;}
static int clearShot(int a,int b,int c,int d){return !blocked;}static int terrainPath(int a,int b,int c,int d,int r){return !blocked;}
static int propBlocks(int x,int z,int r){return prop;}
static int magicEnemyDestination(int i,int*x,int*z){return 0;}
static int startWalk(int i,int dir){walks++;return 1;}static int campaignRoundWalk(int i,int dir){return startWalk(i,dir);}
static void state(Enemy*m,int s){m->state=s;m->frame=m->clock=0;}
static void campaignRhinoImpact(int i){impacts++;}
#include "../../campaign/rhino_ai.inc"
static void reset(void){for(unsigned i=0;i<3;i++)enemies[i]=(Enemy){0};enemies[0]=(Enemy){.x=512,.z=512,.health=1000,.type=6};monsterTypes[6].ai=CAMPAIGN_AI_RHINO;monsterTypes[6].anim[SPECIAL]=(MonsterAnim){6,1};for(unsigned i=0;i<32;i++)rolls[i]=0;cursor=blocked=prop=impacts=walks=0;px=512;pz=2048;playerHealth=70;}
int main(void){
 reset();campaignRhinoDecision(0,px,pz);assert(enemies[0].fear==3&&enemies[0].z==640);for(unsigned t=0;t<30&&enemies[0].fear==3;t++)campaignRhinoTick(0);assert(impacts==1&&enemies[0].state==STAND);campaignRhinoTick(0);assert(impacts==1);
 reset();campaignRhinoDecision(0,px,pz);px+=512;int x=enemies[0].x;for(unsigned t=0;t<10;t++)campaignRhinoTick(0);assert(enemies[0].x==x&&!impacts);for(unsigned t=0;t<200&&enemies[0].fear==3;t++)campaignRhinoTick(0);assert(!enemies[0].fear&&!impacts);
 reset();campaignRhinoDecision(0,px,pz);int z=enemies[0].z;blocked=1;campaignRhinoTick(0);assert(enemies[0].z==z&&!enemies[0].fear&&!impacts);
 reset();enemies[1]=(Enemy){.x=512,.z=1024,.health=100};campaignRhinoDecision(0,px,pz);assert(enemies[0].fear!=3&&!impacts);
 reset();campaignRhinoDecision(0,px,pz);enemies[1]=(Enemy){.x=512,.z=768,.health=100};campaignRhinoTick(0);assert(!enemies[0].fear&&!impacts);
 reset();campaignRhinoDecision(0,px,pz);enemies[0].state=HIT;assert(!campaignRhinoTick(0)&&!enemies[0].fear&&enemies[0].state==HIT);
 reset();prop=1;campaignRhinoDecision(0,px,pz);assert(enemies[0].fear!=3);
 reset();rolls[1]=1;campaignRhinoDecision(0,px,pz);assert(enemies[0].fear==1&&walks==1);
 puts("PASS fixed charge ray, one impact, no homing, bounded lifetime, terrain/prop/actor interception, hit cancellation and circling");
}
