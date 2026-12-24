#pragma once
#include "items.h"
#include "shop.h"
extern unsigned portItemDepth;
Item port_quest_loot(unsigned q,unsigned seed,unsigned level,unsigned baseLevel);
unsigned port_item_gold(uint32_t seed,unsigned level,int hellTerrain);
int port_item_equip(Inventory*,unsigned,unsigned,unsigned,unsigned);
typedef struct {
 int16_t stats[4],damage_percent,damage_flat,to_hit,damage_taken,spell_bonus;
 uint16_t max_hp,max_mana;int16_t armor;
 uint16_t melee_element[4],arrow_element[4]; /* fire min/max, lightning min/max */
 uint8_t resist[3],usable,weapon_low,weapon_high,weapon_flags,combat_flags,life_steal,mana_steal,light_radius,special_flags,armor_pierce;
} ItemEffects;
enum { ITEM_THORNS=1,ITEM_NOMANA=2,ITEM_ZERORES=4,ITEM_DRAIN=8,ITEM_DEMON=16,ITEM_RANDOM_ARROW=32,ITEM_HALF_TRAP=64,ITEM_INFRA=128 };

void port_item_effects(const Inventory*,const unsigned char*,unsigned,unsigned,unsigned,ItemEffects*);
