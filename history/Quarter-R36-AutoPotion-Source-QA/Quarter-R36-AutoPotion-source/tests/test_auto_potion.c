/* Host test of exact production policy. The existing inventory consumer is
 * stubbed with deterministic recovery to isolate selection, time and state. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;
#define ROM_CODE
#define PLAYER_MAX_HP maxHP
#define PLAYER_MAX_MANA maxMP
/* IDs checked against the campaign native item_kinds.h. */
enum { ITEM_HEAL=1, ITEM_MANA=2, ITEM_REJUV=3,
 ITEM_FULL_HEAL=78, ITEM_FULL_MANA=79, ITEM_FULL_REJUV=80, ITEM_ELIXIR_STRENGTH=81 };
enum { FIELD=0, INVENTORY=2, SYSTEM_OPTIONS=7 };
static u8 belt[10],bag[40];
static int playerHealth,magicMana,maxHP,maxMP,quickPage,magicMenu,consumed,lastSlot,allowUse;
static int townUseBelt(unsigned slot){
 assert(slot<sizeof belt);
 if(!allowUse)return 0;
 unsigned item=belt[slot];
 assert(item==ITEM_HEAL||item==ITEM_FULL_HEAL||item==ITEM_MANA||item==ITEM_FULL_MANA||item==ITEM_REJUV||item==ITEM_FULL_REJUV);
 if(item==ITEM_HEAL||item==ITEM_FULL_HEAL||item==ITEM_REJUV||item==ITEM_FULL_REJUV)playerHealth=maxHP;
 if(item==ITEM_MANA||item==ITEM_FULL_MANA||item==ITEM_REJUV||item==ITEM_FULL_REJUV)magicMana=maxMP;
 belt[slot]=0;++consumed;lastSlot=(int)slot;return 1;
}
#include "../auto_potion.inc"
static void reset(void){
 memset(belt,0,sizeof belt);memset(bag,0,sizeof bag);
 maxHP=100;maxMP=6400;playerHealth=100;magicMana=6400;
 quickPage=FIELD;magicMenu=0;autoPotionRestore(0);consumed=0;lastSlot=-1;allowUse=1;
}
static void expect(int wanted){assert(lastSlot==wanted);assert(consumed==(wanted>=0));}
static unsigned assertions;
#define PASS() (++assertions)
int main(void){
 /* Threshold options, strict boundary and independent pools. */
 for(unsigned setting=0;setting<=8;setting++){
  for(int hp=1;hp<=100;hp++){
   reset();autoPotionHP=setting;playerHealth=hp;belt[7]=ITEM_HEAL;
   autoPotionUpdate(0);expect(setting&&hp<(int)setting*10?7:-1);PASS();
  }
  for(int mp=0;mp<=6400;mp+=16){
   reset();autoPotionMP=setting;magicMana=mp;belt[9]=ITEM_MANA;
   autoPotionUpdate(0);expect(setting&&mp*10<6400*(int)setting?9:-1);PASS();
  }
 }
 /* Exhaustive combinations of low/non-low resources and potion availability,
    including ordinary/full versions and irrelevant items. */
 const u8 kinds[]={0,ITEM_HEAL,ITEM_FULL_HEAL,ITEM_MANA,ITEM_FULL_MANA,ITEM_REJUV,ITEM_FULL_REJUV,ITEM_ELIXIR_STRENGTH};
 for(int lowHP=0;lowHP<=1;lowHP++)for(int lowMP=0;lowMP<=1;lowMP++)
 for(unsigned a=0;a<sizeof kinds;a++)for(unsigned b=0;b<sizeof kinds;b++)for(unsigned c=0;c<sizeof kinds;c++){
  reset();autoPotionHP=autoPotionMP=50/10;playerHealth=lowHP?23:100;magicMana=lowMP?9:6400;
  belt[1]=kinds[a];belt[5]=kinds[b];belt[9]=kinds[c];
  /* Compute expected slot by separate direct scans, not production code. */
  int red=-1,blue=-1,yellow=-1;
  for(int i=9;i>=0;i--){
   if(belt[i]==ITEM_HEAL||belt[i]==ITEM_FULL_HEAL)red=i;
   if(belt[i]==ITEM_MANA||belt[i]==ITEM_FULL_MANA)blue=i;
   if(belt[i]==ITEM_REJUV||belt[i]==ITEM_FULL_REJUV)yellow=i;
  }
  int expected=-1;
  if(lowHP&&red>=0)expected=red;
  else if(lowMP&&blue>=0)expected=blue;
  else if((lowHP||lowMP)&&red<0&&blue<0)expected=yellow;
  u8 old[10];memcpy(old,belt,sizeof belt);autoPotionUpdate(0);expect(expected);
  for(int i=0;i<10;i++)assert(belt[i]==(i==expected?0:old[i]));PASS();
 }
 /* No bag access, no consumption of unrelated belt items. */
 reset();autoPotionHP=8;playerHealth=1;bag[0]=ITEM_FULL_HEAL;belt[0]=ITEM_ELIXIR_STRENGTH;
 autoPotionUpdate(0);expect(-1);assert(bag[0]==ITEM_FULL_HEAL&&belt[0]==ITEM_ELIXIR_STRENGTH);PASS();
 /* Both settings and old quest flags round-trip, including invalid nibbles. */
 for(unsigned q=0;q<4;q++)for(unsigned h=0;h<9;h++)for(unsigned m=0;m<9;m++){
  reset();autoPotionHP=h;autoPotionMP=m;unsigned packed=autoPotionPack(q);
  autoPotionRestore(packed);assert(autoPotionHP==h&&autoPotionMP==m&&(packed&3)==q);PASS();
 }
 for(unsigned q=0;q<4;q++){autoPotionRestore(q);assert(!autoPotionHP&&!autoPotionMP);PASS();}
 autoPotionRestore((15u<<2)|(9u<<6)|3u);assert(!autoPotionHP&&!autoPotionMP);PASS();
 assert(autoPotionClamp(-1)==0&&autoPotionClamp(9)==8&&autoPotionClamp(4)==4);PASS();
 /* Death and menu guards. */
 reset();autoPotionHP=8;playerHealth=0;belt[0]=ITEM_HEAL;autoPotionUpdate(16384);expect(-1);PASS();
 reset();autoPotionHP=8;playerHealth=1;belt[0]=ITEM_HEAL;quickPage=INVENTORY;autoPotionUpdate(16384);expect(-1);PASS();
 quickPage=FIELD;magicMenu=1;autoPotionUpdate(16384);expect(-1);PASS();
 magicMenu=0;autoPotionUpdate(0);expect(0);PASS();
 /* Shared one-second cooldown and recheck after recovery. */
 reset();autoPotionHP=autoPotionMP=8;playerHealth=1;magicMana=0;
 belt[0]=ITEM_HEAL;belt[1]=ITEM_FULL_MANA;belt[2]=ITEM_FULL_REJUV;
 autoPotionUpdate(0);expect(0);
 autoPotionUpdate(16383);assert(consumed==1&&belt[1]);
 quickPage=SYSTEM_OPTIONS;autoPotionUpdate(90000);assert(consumed==1&&autoPotionCooldown==1);
 quickPage=FIELD;autoPotionUpdate(1);assert(consumed==2&&lastSlot==1&&belt[2]);
 autoPotionUpdate(16384);assert(consumed==2&&belt[2]);
 playerHealth=1;magicMana=0;autoPotionUpdate(0);assert(consumed==3&&lastSlot==2);
 autoPotionUpdate(16384);assert(consumed==3);PASS();
 /* A failed inventory consumer does not start cooldown or delete a slot. */
 reset();autoPotionHP=8;playerHealth=1;belt[8]=ITEM_HEAL;allowUse=0;
 autoPotionUpdate(0);expect(-1);assert(!autoPotionCooldown&&belt[8]);
 allowUse=1;autoPotionUpdate(0);expect(8);PASS();
 /* Variable maxima and fractional-mana comparisons. */
 reset();maxHP=73;maxMP=19264;autoPotionHP=3;autoPotionMP=2;
 playerHealth=22;magicMana=3853;belt[0]=ITEM_HEAL;belt[1]=ITEM_MANA;
 autoPotionUpdate(0);expect(-1);playerHealth=21;autoPotionUpdate(0);expect(0);PASS();
 printf("PASS: %u policy scenarios (thresholds, all potion combinations, settings, guards, cooldown)\n",assertions);
 return 0;
}
