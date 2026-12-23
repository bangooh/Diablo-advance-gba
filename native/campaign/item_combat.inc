/* Adapted from pinned game-source/src/item_effects.inc. Damage components
 * resolve together so a kill produces exactly one reward/experience callback. */
#ifndef CAMPAIGN_UNIQUES
#include "monster_classes.h"
#endif
static ROM_CODE unsigned townWeaponType(void){
 if(!(townEffects.usable&(1u<<EQUIP_HAND)))return 0;
 for(unsigned i=0;i<ITEM_SLOTS;i++){const Item*it=&townInventory.items[i];if(it->kind<ITEM_COUNT&&it->pos==40+EQUIP_HAND){const BaseItemDef*b=item_base(it->kind);return b?(unsigned)b->type:0;}}
 return 0;
}
static ROM_CODE unsigned townElementRoll(unsigned seed,int bow,unsigned element){
 const u16*r=(bow?townEffects.arrow_element:townEffects.melee_element)+2*element;
 unsigned high=r[1]<r[0]?r[0]:r[1];
 return r[0]+item_seed(seed^(element?0x9e3779b9u:0x91e10da5u))%(high-r[0]+1);
}
static ROM_CODE void townKnockback(int i,int x,int z){
 Enemy*m=&enemies[i];if(m->health<=0||stoneTicks[i])return;
 int dx=m->x-x,dz=m->z-z,d=direction(dx,dz);
 int nx=m->x+sine[d],nz=m->z+sine[(d+64)&255];
 if(occupied(nx,nz,i)||!terrainPath(m->x,m->z,nx,nz,40))return;
 m->x=m->fromX=m->toX=nx;m->z=m->fromZ=m->toZ=nz;
 state(m,HIT);
}
static ROM_CODE void townWeaponHit(int i,unsigned physical,unsigned fire,unsigned lightning){
 if((unsigned)i>=MONSTER_COUNT||enemies[i].health<=0)return;
 unsigned kind=enemies[i].type,r=campaignDifficulty==2?campaignMonsterHellResist[kind]:campaignMonsterResist[kind];
 fire=(r&2)?0:(r&16)?fire/4:fire;
 lightning=(r&4)?0:(r&32)?lightning/4:lightning;
 unsigned total=physical+fire+lightning;
 if(total)hurtEnemy(i,total>0x1ffffffu?0x7fffffc0:(int)(total*64));
}
static ROM_CODE void townMeleeHit(int i,unsigned damage){
 if((unsigned)i>=MONSTER_COUNT||enemies[i].health<=0||!damage)return;
 unsigned kind=enemies[i].type,seed=logicTicks^((i+1)*0x632be5abu);
 CampaignHero*h=&campaignHeroes[playerClass];
 if(!playerClass&&item_seed(seed^0x43524954u)%100<h->level)damage*=2;
 if(campaignMonsterDemon[kind]){if(townEffects.special_flags&ITEM_DEMON)damage*=3;}
 else{unsigned type=townWeaponType();int undead=kind<6?(monsterTypes[kind].ai==ZOMBIE||monsterTypes[kind].ai==SKELETON):campaignMonsterUndead[kind];
  if(type==1||type==4){if((type==1)==undead)damage-=damage>>1;else damage+=damage>>1;}}
 unsigned life=damage*townEffects.life_steal*64/100+h->reserved;
 if((townEffects.combat_flags&128)&&damage)life+=item_seed(seed^0x554e4443u)%(damage*8);
 h->reserved=life%64;playerHealth+=life/64;
 if(playerHealth>=PLAYER_MAX_HP){playerHealth=PLAYER_MAX_HP;h->reserved=0;}
 if(!(townEffects.special_flags&ITEM_NOMANA)){magicMana+=damage*townEffects.mana_steal*64/100;if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;}
 townWeaponHit(i,damage,townElementRoll(seed,0,0),townElementRoll(seed,0,1));
 if(townEffects.combat_flags&8)townKnockback(i,px,pz);
}
static ROM_CODE void townItemTick(void){
 if(townEffects.special_flags&ITEM_NOMANA)magicMana=0;
 if(!inTown&&playerHealth>0&&(townEffects.special_flags&ITEM_DRAIN)){
  CampaignHero*h=&campaignHeroes[playerClass];if(++h->drainFraction==16){h->drainFraction=0;playerHealth--;}
 }
}
