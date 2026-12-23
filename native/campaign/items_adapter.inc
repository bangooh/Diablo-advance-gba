/* Inventory/shops use the port's stable IDs, 16-byte Item and atomic transactions. */
static ROM_CODE void townInitItems(void){
 portItemDepth=dungeonFloorNumber+1;items_init(&townInventory,playerClass);
 townShopSeed=dungeonSeed?dungeonSeed:1;
 unsigned level=smith_store_level(dungeonFloorNumber+1,campaignHeroes[playerClass].level,0);
 for(unsigned i=0;i<VENDOR_COUNT;i++)smith_stock_init(&townStocks[i],item_seed(townShopSeed+i*0x13251u),level);
 townPremium=(PremiumRows){0};premium_refresh(&townStocks[VENDOR_PREMIUM],&townPremium,campaignHeroes[playerClass].level,1);
 townPendingSlot=0;townWirtPaid=0;for(unsigned i=0;i<37;i++)townBookLevels[i]=0;
 for(unsigned i=0;i<TOWN_ITEM_POOL;i++)townDropItems[i]=(Item){.kind=ITEM_EMPTY};
}
static ROM_CODE int townLegacyKind(unsigned kind){
 static const u8 ids[]={ITEM_EMPTY,ITEM_GOLD,ITEM_HEAL,ITEM_MANA,ITEM_FALCHION,ITEM_HUNTERS_BOW,ITEM_STAFF,ITEM_EMPTY};
 return kind<8?ids[kind]:kind-8;
}
static u8 townInventoryGrid[40];
static unsigned townInventoryGridKey;
static int townInventoryGridValid;
static ROM_CODE int townInventorySlot(void){
 if(bagY<BAG_HEIGHT){
  const u8*p=(const u8*)&townInventory;unsigned key=2166136261u;
  for(unsigned i=0;i<sizeof townInventory;i++)key=(key^p[i])*16777619u;
  if(!townInventoryGridValid||townInventoryGridKey!=key){
   townInventoryGridValid=items_grid(&townInventory,townInventoryGrid);
   townInventoryGridKey=key;if(!townInventoryGridValid)return -1;
  }
  unsigned slot=townInventoryGrid[bagY*10+bagX];return slot<ITEM_SLOTS?(int)slot:-1;
 }
 if(bagY!=4)return -1;for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind<ITEM_COUNT&&townInventory.items[i].pos==40+bagX)return i;
 return -1;
}
static ROM_CODE unsigned townWeaponDamage(unsigned roll,int bow){
 unsigned low=townEffects.weapon_low,high=townEffects.weapon_high;if(high<low)high=low;int damage=low+roll%(high-low+1);damage+=damage*townEffects.damage_percent/100+townEffects.damage_flat+campaignAttributeDamage(bow);return damage>0?damage:1;
}
static ROM_CODE int townArmor(void){return townEffects.armor;}
/* Derived only when equipment effects change. Do not serialize appearance. */
static ROM_CODE unsigned equippedArmorTier(void){
 if(!(townEffects.usable&(1u<<EQUIP_CHEST)))return 0;
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item*it=&townInventory.items[i];
  if(it->pos!=PORT_BAG_CELLS+EQUIP_CHEST||it->kind>=ITEM_COUNT)continue;
  const BaseItemDef*b=item_base(it->kind);
  return !b?0:b->type==9?2:b->type==8?1:0;
 }
 return 0;
}
static ROM_CODE void townSyncEquipment(void){
 CampaignHero*h=&campaignHeroes[playerClass];port_item_effects(&townInventory,h->stats,h->hpQ6,h->manaQ6,playerClass,&townEffects);shieldEquipped=!!(townEffects.usable&(1u<<EQUIP_SHIELD));if(townEffects.special_flags&ITEM_NOMANA)magicMana=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 armorTier=equippedArmorTier();
 dungeonEquipmentLight(townEffects.light_radius);
#endif
}
/* An item cast is independent of learned spells. Verify the same source
 * both when the request is made and at the animation's release frame. */
static u8 townPendingKind;
static ROM_CODE int townCastSource(const Item*it){
 return item_scroll(it)||(item_is_staff(it)&&it->pos==PORT_BAG_CELLS+EQUIP_HAND
   &&(townEffects.usable&(1u<<EQUIP_HAND))&&it->charges);
}
static ROM_CODE int townCastValid(void){
 if(townPendingSlot<1||townPendingSlot>ITEM_SLOTS)return 0;
 const Item*it=&townInventory.items[townPendingSlot-1];
 return it->kind==townPendingKind&&it->seed==townPendingSeed
  &&item_spell(it)==(unsigned)magicCastId&&townCastSource(it);
}
static ROM_CODE void townCastCommit(void){
 if(townCastValid()){
  Item*it=&townInventory.items[townPendingSlot-1];
  if(item_scroll(it))*it=(Item){.kind=ITEM_EMPTY};else it->charges--;
 }
 townPendingSlot=0;
}
static ROM_CODE int townCastItem(unsigned slot){
 if(slot>=ITEM_SLOTS||attackActive||campaignRecoveryTicks){inventoryNotice="Cannot cast now";return 0;}
 const Item*it=&townInventory.items[slot];unsigned spell=item_spell(it);
 if(magicCastRestriction(spell)){inventoryNotice="Cannot cast here";return 0;}
 if(!townCastSource(it)){inventoryNotice=it->charges?"Staff not usable":"Staff is empty";return 0;}
 if(!magicCanPay(spell,0)){inventoryNotice="Not enough mana or life";return 0;}
 townPendingSlot=slot+1;townPendingSeed=it->seed;townPendingKind=it->kind;
 magicStartCast(spell,magicEffectiveLevel(spell));quickPage=FIELD;return 1;
}
static ROM_CODE int townUseRecord(Item*it,unsigned slot){
 unsigned kind=it->kind;if(kind>=ITEM_COUNT)return 0;
 if(kind==ITEM_HEAL||kind==ITEM_MANA||kind==ITEM_REJUV||kind==ITEM_FULL_HEAL||kind==ITEM_FULL_MANA||kind==ITEM_FULL_REJUV){
  int heal=kind!=ITEM_MANA&&kind!=ITEM_FULL_MANA,mana=kind!=ITEM_HEAL&&kind!=ITEM_FULL_HEAL;
  if(playerHealth<=0)return 0;
  int full=kind==ITEM_FULL_HEAL||kind==ITEM_FULL_MANA||kind==ITEM_FULL_REJUV;
  unsigned roll=item_seed(logicTicks^((unsigned)playerHealth<<16)^magicMana)|1;unsigned q=PLAYER_MAX_HP/4;if(!q)q=1;roll^=roll<<13;roll^=roll>>17;roll^=roll<<5;unsigned hp=(q/2+roll%q)*(playerClass==0?4:playerClass==1?3:2)/2;q=PLAYER_MAX_MANA/256;if(!q)q=1;roll^=roll<<13;roll^=roll>>17;roll^=roll<<5;unsigned mp=(q/2+roll%q)*(playerClass==2?4:playerClass==1?3:2)/2;
  if(heal){playerHealth+=full?PLAYER_MAX_HP:hp;if(playerHealth>PLAYER_MAX_HP)playerHealth=PLAYER_MAX_HP;}
  if(mana&&!(townEffects.special_flags&ITEM_NOMANA)){magicMana+=full?PLAYER_MAX_MANA:mp*64;if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;}
  *it=(Item){.kind=ITEM_EMPTY};return 1;
 }
 if(kind==ITEM_SPECTRAL_ELIXIR){
  if(campaignQuests.state[1]!=3||playerHealth<=0){inventoryNotice="Show this to Adria first";return 0;}
  CampaignHero*h=&campaignHeroes[playerClass];
  for(unsigned stat=0;stat<4;stat++){unsigned room=campaignLimits[playerClass][stat]-h->stats[stat],gain=room<3?room:3;h->stats[stat]+=gain;if(stat==3)h->hpQ6+=gain*(playerClass==0?128:64);if(stat==1)h->manaQ6+=gain*(playerClass==2?128:64);}
  *it=(Item){.kind=ITEM_EMPTY};campaignApplyHero();inventoryNotice="All attributes increased";return 1;
 }
 if(kind>=ITEM_ELIXIR_STRENGTH&&kind<=ITEM_ELIXIR_VITALITY){
  unsigned stat=kind-ITEM_ELIXIR_STRENGTH;CampaignHero*h=&campaignHeroes[playerClass];
  if(h->stats[stat]>=campaignLimits[playerClass][stat]){*it=(Item){.kind=ITEM_EMPTY};return 1;}
  h->stats[stat]++;if(stat==3)h->hpQ6+=(playerClass==0?128:64);if(stat==1)h->manaQ6+=(playerClass==2?128:64);
  *it=(Item){.kind=ITEM_EMPTY};campaignApplyHero();return 1;
 }
 if(item_is_spell(it)){
  if(item_scroll(it))return townCastItem(slot);
  unsigned spell=item_spell(it),level=magicBookLevel(spell);
  if(!magicSupported(spell)||!spell_defs[spell].book||level>=15||
     townEffects.stats[1]<(int)magicBookRequirement(spell)||playerHealth<=0){
   inventoryNotice="Cannot learn this book";return 0;
  }
  townBookLevels[spell]=level+1;
  if(!(townEffects.special_flags&ITEM_NOMANA)){
   magicMana+=spell_defs[spell].mana*64;
   if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;
  }
  *it=(Item){.kind=ITEM_EMPTY};inventoryNotice="Spell book learned";return 1;
 }
 if(kind==ITEM_SCROLL_IDENTIFY){
  for(unsigned i=0;i<ITEM_SLOTS;i++)if(i!=slot&&townInventory.items[i].kind<ITEM_COUNT&&item_unidentified(&townInventory.items[i])){
   townInventory.items[i].enchant|=0x8000;*it=(Item){.kind=ITEM_EMPTY};
   if(townInventory.items[i].pos>=PORT_BAG_CELLS)campaignApplyHero();
   inventoryNotice="Item identified";return 1;
  }
  inventoryNotice="Nothing to identify";return 0;
 }
 if(item_is_staff(it)&&it->pos==40+EQUIP_HAND&&item_spell(it))return townCastItem(slot);
 const ItemDef*d=&item_defs[kind];
 if(it->pos<PORT_BAG_CELLS&&d->slot==EQUIP_HAND&&((!!(item_flags(it)&ITEM_BOW))!=(playerClass==1))){inventoryNotice="Weapon needs another class";return 0;}
 int result=port_item_equip(&townInventory,slot,townEffects.stats[0],townEffects.stats[1],townEffects.stats[2]);
 inventoryNotice=result==INV_OK?"":result==INV_FULL?"Backpack full":"Requirements not met";
 if(result==INV_OK)campaignApplyHero();
 return result==INV_OK;
}
static ROM_CODE int townUseItem(unsigned slot){return slot<ITEM_SLOTS?townUseRecord(&townInventory.items[slot],slot):0;}
static unsigned townBeltCode(unsigned k){return k>=ITEM_HEAL&&k<=ITEM_REJUV?k:k>=ITEM_FULL_HEAL&&k<=ITEM_ELIXIR_VITALITY?k-ITEM_FULL_HEAL+4:0;}
static ROM_CODE int townBeltAdd(unsigned kind){if(!townBeltCode(kind))return 0;for(unsigned i=0;i<10;i++)if(!belt[i]){belt[i]=kind;return 1;}return 0;}
static ROM_CODE int townUseBelt(unsigned slot){if(slot>=10||!belt[slot])return 0;Item it=item_create(belt[slot],1);if(!townUseRecord(&it,ITEM_SLOTS))return 0;if(it.kind==ITEM_EMPTY)belt[slot]=0;return 1;}
/* Port durability event probabilities; deterministic tick hash avoids extra AI RNG. */
static ROM_CODE void townWear(unsigned event){
 if(inTown||playerHealth<=0)return;unsigned roll=item_seed(logicTicks^((event+1)*0x632be5abu)),slot;
 if(event<2){if(roll%(event?40:30))return;slot=EQUIP_HAND;if(!(townEffects.usable&(1u<<slot))){if(event)return;slot=EQUIP_SHIELD;}}
 else if(event==2){if(roll%10)return;slot=EQUIP_SHIELD;}
 else{if(!(roll%4))return;unsigned mask=townEffects.usable;if(!(mask&((1u<<EQUIP_HEAD)|(1u<<EQUIP_CHEST))))return;slot=!(mask&(1u<<EQUIP_HEAD))?EQUIP_CHEST:!(mask&(1u<<EQUIP_CHEST))?EQUIP_HEAD:item_seed(roll)%3?EQUIP_CHEST:EQUIP_HEAD;}
 if(!(townEffects.usable&(1u<<slot)))return;
 for(unsigned i=0;i<ITEM_SLOTS;i++){Item*it=&townInventory.items[i];if(it->kind>=ITEM_COUNT||it->pos!=40+slot)continue;unsigned dur=item_durability(it);if(!dur||dur==ITEM_INDESTRUCTIBLE)return;item_set_durability(it,dur-1);if(dur==1){*it=(Item){.kind=ITEM_EMPTY};campaignApplyHero();}return;}
}
static ROM_CODE int townMagicDamage(int damage,unsigned spell){unsigned e=spell_defs[spell].element;if(e>0&&e<4)damage=damage*(100-townEffects.resist[e==1?2:e==2?0:1])/100;return damage;}
