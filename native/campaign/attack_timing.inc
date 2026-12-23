/* Native attack_frames and speed affix rules from item_effects.inc.
 * Pin equipment timing at attack entry, independently of rendering rate. */
static u8 campaignAttackBase,campaignAttackSkip,campaignAttackImpact;
/* Recovery and shield animation durations from game_recovery_duration().
 * Latch the length on impact, before durability loss can change the gear. */
static ROM_CODE unsigned campaignRecoveryDuration(int block){
 static const u8 hit[3]={6,7,8},shield[3]={2,4,6};
 unsigned flags=townEffects.combat_flags;
 unsigned frames=block?((flags&64)?2:shield[playerClass]):hit[playerClass]-((flags>>4)&3);
 return (frames*16384+19)/20;
}
static ROM_CODE void campaignBeginAttack(void){
 static const u8 frames[3][6][2]={
  {{16,9},{16,9},{20,10},{16,11},{16,11},{16,9}},
  {{18,10},{18,10},{22,13},{16,11},{12,7},{18,10}},
  {{20,12},{16,12},{24,16},{16,12},{20,16},{16,9}}
 };
 unsigned type=0,speed=townEffects.combat_flags&7;
 if(townEffects.usable&(1u<<EQUIP_HAND)){unsigned weapon=townWeaponType();type=(townEffects.weapon_flags&ITEM_BOW)?4:weapon==2?2:weapon==10?3:1;}
 else if(townEffects.usable&(1u<<EQUIP_SHIELD))type=5;
 if(type==4&&speed>2)speed=0;
 if(speed)speed=speed==4?2:speed-1;
 campaignAttackBase=frames[playerClass][type][0];campaignAttackImpact=frames[playerClass][type][1];campaignAttackSkip=speed;
}
static ROM_CODE int campaignAttackDuration(void){return ((campaignAttackBase-campaignAttackSkip)*16384+19)/20;}
static ROM_CODE int campaignAttackRelease(void){return ((campaignAttackImpact-1-campaignAttackSkip)*16384+19)/20;}
static ROM_CODE int campaignWeaponFrame(unsigned count){
 unsigned tick=attackTime*20/16384+campaignAttackSkip,frame=tick*count/(campaignAttackBase?campaignAttackBase:16);
 return frame<count?frame:count-1;
}
