#define main raiders_main
#include "test_raiders_ai.c"
#undef main
static int hits;
static int campaignNativeStrike(int i,int special){assert(!special);hits++;return 1;}
#include "../../campaign/counselor.inc"
int main(void){
 Enemy*m=enemies;
 for(int k=92;k<=95;k++){
  *m=(Enemy){.type=k,.health=30,.maxHealth=100};
  cursor=hits=blocked=0;
  counselDecision(0,1,1,0);assert(m->rally==COUNSEL_OUT&&campaignNoMissile(m)&&campaignNoStone(m));
  for(int j=0;j<20;j++){assert(m->frame==j);counselFade(m);}
  assert(campaignHidden(m));blocked=1;counselDecision(0,1,1,0);
  assert(!campaignHidden(m)&&!counselRelocating(m)&&m->rally==COUNSEL_IN);
  for(int j=19;j>=0;j--){assert(m->frame==j);counselFade(m);}
  assert(m->rally==SNEAK_VISIBLE&&!campaignNoStone(m)&&!campaignNoMissile(m));
  m->health=100;rolls[cursor]=99;counselDecision(0,1,1,0);assert(m->delayed==2&&!hits);
  m->wait=0;rolls[cursor]=99;counselDecision(0,1,1,0);assert(hits==1&&m->delayed==1&&m->state==ATTACK);
  state(m,STAND);m->fear=1;m->healTries=0;blocked=0;
  for(int j=0;j<21;j++)counselDecision(0,1,12,0);
  assert(!m->fear&&m->rally==COUNSEL_IN);
 }
 puts("PASS 4 counselor bodies, 20+20 poses, blocked recovery, immunity, delayed Flash and circling bound");
 return 0;
}
