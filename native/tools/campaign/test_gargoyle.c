#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define ROM_CODE
enum{STAND,WALK,ATTACK,HIT,DEATH,SPECIAL,CAMPAIGN_AI_GARG};
typedef struct{unsigned count,rate;} MonsterAnim;
typedef struct{unsigned ai;MonsterAnim anim[6];} MonsterType;
typedef struct{int x,z,health,maxHealth;unsigned type,rally,wait,delayed,healTries,state,clock,frame,fear;} Enemy;
static Enemy enemies[1];static MonsterType monsterTypes[1];static unsigned campaignMonsterIntelligence[1]={2};static int px,pz,blocked;
static int absi(int n){return abs(n);}static int clearShot(int a,int b,int c,int d){return !blocked;}
static unsigned randomN(unsigned n){return 0;}static void state(Enemy*m,int s){m->state=s;m->frame=m->clock=0;}
static int direction(int x,int z){return 0;}static int startWalk(int i,int d){if(blocked)return 0;enemies[i].z-=256;return 1;}
#include "../../campaign/gargoyle.inc"
int main(void){
 Enemy*m=&enemies[0];*m=(Enemy){.health=6400,.maxHealth=6400};monsterTypes[0].ai=CAMPAIGN_AI_GARG;monsterTypes[0].anim[SPECIAL]=(MonsterAnim){12,2};
 pz=2000;assert(campaignGargoyleTick(0)&&!m->rally&&m->frame==0);
 pz=500;blocked=1;assert(campaignGargoyleTick(0)&&!m->rally);blocked=0;
 assert(campaignGargoyleTick(0)&&m->rally==1&&m->healTries==24);
 for(int i=0;i<24;i++){assert(campaignGargoyleTick(0));assert(m->frame<12);}assert(m->state==STAND&&!m->healTries);
 m->health=1600;assert(campaignGargoyleDecision(0,0,2000)&&m->rally==2&&m->fear==4);
 for(int i=0;i<24;i++)assert(campaignGargoyleTick(0));assert(m->health==1600);
 for(int i=0;i<48;i++)assert(campaignGargoyleTick(0));assert(m->health==6400&&m->rally==1&&m->healTries==24);
 m->health=0;assert(!campaignGargoyleTick(0));
 puts("PASS statue visibility gate,24-tick wake/reverse clips,native Q6 healing,full-health wake,no healing dead actors");
}
