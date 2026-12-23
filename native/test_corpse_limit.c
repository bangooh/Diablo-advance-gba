/* Old corpses are removed once more than CORPSE_LIMIT lie on the floor. */
#include <assert.h>
#include <stdio.h>
#define HOST_TEST
#include "main.c"
static u16 canvas[240*160/2];
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=canvas;initFloor();reset();
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){0};
 const int deaths=CORPSE_LIMIT+5;
 for(int i=0;i<deaths;i++){
  Enemy*m=&enemies[i];*m=(Enemy){.x=4000+i*64,.z=5000,.type=i%6,.heading=i*20};
  settleCorpse(m);
  int count=0;for(int j=0;j<MONSTER_COUNT;j++)count+=enemies[j].corpse!=0;
  assert(count==(i+1<CORPSE_LIMIT?i+1:CORPSE_LIMIT));
 }
 for(int i=0;i<deaths;i++){
  const Enemy*m=&enemies[i];
  if(i<deaths-CORPSE_LIMIT)assert(!m->corpse&&m->x==0&&m->z==0&&m->health<=0);
  else assert(m->corpse==2&&m->x==4000+i*64);
 }
 printf("PASS %d deaths keep the newest %d corpses; older ones are stored like revisited dead\n",deaths,CORPSE_LIMIT);
 return 0;
}
