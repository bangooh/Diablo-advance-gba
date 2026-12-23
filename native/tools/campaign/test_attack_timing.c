#include <assert.h>
#include <stdio.h>
#include <stdint.h>
typedef uint8_t u8;
#define ROM_CODE
enum {EQUIP_HAND=0,EQUIP_SHIELD=2,ITEM_BOW=1};
static unsigned playerClass,attackTime,weapon;
static struct{unsigned usable,combat_flags,weapon_flags;}townEffects;
static unsigned townWeaponType(void){return weapon;}
#include "../../campaign/attack_timing.inc"
int main(void){
 townEffects.usable=1;weapon=1;campaignBeginAttack();assert(campaignAttackDuration()==13108&&campaignAttackRelease()==6554);
 townEffects.combat_flags=1;campaignBeginAttack();assert(campaignAttackDuration()==13108);
 townEffects.combat_flags=2;campaignBeginAttack();assert(campaignAttackDuration()==12288&&campaignAttackRelease()==5735);
 townEffects.combat_flags=3;campaignBeginAttack();assert(campaignAttackDuration()==11469&&campaignAttackRelease()==4916);
 townEffects.combat_flags=4;campaignBeginAttack();assert(campaignAttackDuration()==11469);
 playerClass=1;townEffects.weapon_flags=ITEM_BOW;campaignBeginAttack();assert(campaignAttackDuration()==9831&&campaignAttackRelease()==4916);
 townEffects.combat_flags=2;campaignBeginAttack();assert(campaignAttackDuration()==9012&&campaignAttackRelease()==4096);
 playerClass=2;weapon=10;townEffects.weapon_flags=0;townEffects.combat_flags=0;campaignBeginAttack();assert(campaignAttackDuration()==13108&&campaignAttackRelease()==9012);
 for(unsigned c=0;c<3;c++)for(unsigned type=0;type<6;type++)for(unsigned speed=0;speed<=4;speed++){
  playerClass=c;townEffects.usable=type==0?0:type==5?4:1;townEffects.weapon_flags=type==4?ITEM_BOW:0;weapon=type==2?2:type==3?10:1;townEffects.combat_flags=speed;campaignBeginAttack();
  assert(campaignAttackRelease()>0&&campaignAttackRelease()<campaignAttackDuration());int duration=campaignAttackDuration();townEffects.combat_flags=0;assert(campaignAttackDuration()==duration);
  for(attackTime=0;attackTime<=(unsigned)duration+2048;attackTime+=91)assert(campaignWeaponFrame(16)>=0&&campaignWeaponFrame(16)<16);
 }
 puts("PASS three classes, six weapon categories, five speed tiers, bow exclusions, pinned timing and bounded frames");
 for(unsigned cls=0;cls<3;cls++)for(unsigned tier=0;tier<4;tier++)for(unsigned fast=0;fast<2;fast++){
  playerClass=cls;townEffects.combat_flags=(tier<<4)|(fast<<6)|15|128;
  assert(campaignRecoveryDuration(0)==((6+cls-tier)*16384+19)/20);
  assert(campaignRecoveryDuration(1)==((fast?2:2+2*cls)*16384+19)/20);
 }
 puts("PASS three classes, four hit recovery tiers, standard and fast block durations");
}
