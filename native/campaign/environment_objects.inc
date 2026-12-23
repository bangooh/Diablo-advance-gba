/* Same fountain and reward rules as the supplied gameplay reference's
 * fountain_objects.inc. Place after existing props, never before them.
 * Keep earlier campaigns exactly as archived, including saves with a hero,
 * monster or floor item already occupying a new object's prospective site. */
static ROM_CODE void placeEnvironmentObjects(void){
 if(!(questWorldVersion&2)||worldPropCount>=PROP_MAX||dungeonFloorNumber>=15||inTown)return;
 unsigned s=item_seed(dungeonSeed^0x454e5632u)|1;
 unsigned spring=PROP_BLOOD_FOUNTAIN+lootRoll(&s,4),stand=PROP_BOOKSTAND+lootRoll(&s,3);
 unsigned c=lootRoll(&s,6400),placed=0;
 /* Flood the walkable component with ordinary doors passable. This queue
  * is shared with terrain generation, before any rendered surfaces exist. */
 if(!questSiteCount)questFlood();
 for(unsigned n=0;n<6400&&placed<2&&worldPropCount<PROP_MAX;n++){
  c+=101;if(c>=6400)c-=6400;
  if(dungeonCells[c]!=1||!(connectedCells[c>>3]&(1<<(c&7))))continue;
  int x=c%80,z=c/80;
  if(x<3||z<3||x>=77||z>=77)continue;
  if((absi(x-(dungeonSpawnX>>8))<=5&&absi(z-(dungeonSpawnZ>>8))<=5)||
     (absi(x-dungeonDownX)<=5&&absi(z-dungeonDownZ)<=5))continue;
  if(dungeonFloorNumber==1&&campaignWaterEntry&&absi(x-campaignWaterEntry%80)<=3&&absi(z-campaignWaterEntry/80)<=3)continue;
  if(dungeonFloorNumber==2&&campaignKingOrigin&&absi(x-campaignKingOrigin%80-12)<=4&&absi(z-campaignKingOrigin/80-7)<=4)continue;
  if(dungeonFloorNumber==5&&x>=campaignBoneOrigin%80-2&&x<campaignBoneOrigin%80+20&&z>=campaignBoneOrigin/80-2&&z<campaignBoneOrigin/80+18)continue;
  if(dungeonFloorNumber==9&&campaignAnvilCell&&absi(x-campaignAnvilCell%80)<=2&&absi(z-campaignAnvilCell/80)<=2)continue;
  int ok=1;
  /* Keep an open ring, so no exit or isolated passage can be filled.
   * Exclude the edges of all layered quest rooms even after gates open. */
  for(int j=-1;j<=1&&ok;j++)for(int i=-1;i<=1;i++)
   if(dungeonCells[(z+j)*80+x+i]!=1||questReserved(x+i,z+j)){ok=0;break;}
  if(!ok)continue;
  int wx=x*256+128,wz=z*256+128;
  for(int j=0;j<worldPropCount;j++)
   if(distanceSq(wx,wz,worldProps[j].x,worldProps[j].z)<768*768){ok=0;break;}
  if(!ok)continue;
  addWorldProp(wx,wz,placed?stand:spring);
  if(questSiteCount<sizeof questSites/sizeof questSites[0])questSites[questSiteCount++]=c;
  placed++;
 }
}
static ROM_CODE void fountainStat(unsigned stat,int delta){
 CampaignHero*h=&campaignHeroes[playerClass];
 int value=h->stats[stat]+delta,limit=campaignLimits[playerClass][stat];
 if(value<0)value=0;if(value>limit)value=limit;
 delta=value-h->stats[stat];h->stats[stat]=value;
 if(stat==1){
  int mana=h->manaQ6+delta*(playerClass==2?128:64);
  h->manaQ6=mana<0?0:mana>63999?63999:mana;
 }
 if(stat==3){
  int hp=h->hpQ6+delta*(playerClass==0?128:64);
  h->hpQ6=hp<64?64:hp>63999?63999:hp;
 }
 campaignApplyHero();
}
extern int game_spell_supported(unsigned spell);
static ROM_CODE Item environmentBook(unsigned seed){
 if(!lootRoll(&seed,5)){
  Item it=item_create(ITEM_BOOK_FIRE,seed);it.flags=game_spell_book(seed,portItemDepth);return it;
 }
 /* Only ordinary scrolls (misc 21), not targeted scrolls (misc 22). */
 unsigned count=0;u8 choices[BASE_ITEM_COUNT];
 for(unsigned i=0;i<BASE_ITEM_COUNT;i++){
  const BaseItemDef*b=&base_item_defs[i];
  if(b->drop_rate&&!b->type&&b->misc==21&&b->min_level<=2*portItemDepth&&
     (b->spell==5||game_spell_supported(b->spell)))choices[count++]=b->spell;
 }
 unsigned spell=count?choices[lootRoll(&seed,count)]:5;
 if(spell==5)return item_create(ITEM_SCROLL_IDENTIFY,seed);
 Item it=item_create(ITEM_BOOK_FIRE,seed);it.flags=128|spell;return it;
}
static ROM_CODE Item environmentGear(int armor,unsigned seed){
 unsigned depth=portItemDepth,type,good,level=2*depth;
 if(armor){
  unsigned roll=lootRoll(&seed,2);
  type=depth<=5?6:depth<=9?8:9;
  good=depth<=5||depth>=13?1:depth<=9?roll:0;
 }else{type=1+lootRoll(&seed,4);good=depth>4;}
 u8 choices[ITEM_COUNT];unsigned count=0;
 for(unsigned k=1;k<ITEM_COUNT;k++){
  const BaseItemDef*b=item_base(k);
  if(item_defs[k].weight&&b->drop_rate&&b->type==(int)type&&b->min_level<=level)choices[count++]=k;
 }
 if(!count)return item_create(ITEM_HEAL,seed);
 unsigned k=choices[lootRoll(&seed,count)];
 Item it=item_create_level(k,seed,level);item_generate_magic(&it,level,good);return it;
}
static ROM_CODE int useEnvironmentObject(unsigned index){
 const WorldProp*p=&worldProps[index];
 if(playerHealth<=0||inTown||(spentProps&(1u<<index)))return 0;
 unsigned seed=item_seed(campaignSeed^(lootRegion()*0x9e3779b9u)^
      ((((unsigned)p->x>>8)+(p->z>>8)*80u)*0x45d9f3bu)^0x5348524eu)|1u;
 switch(p->kind){
 case PROP_BLOOD_FOUNTAIN:
  if(playerHealth<PLAYER_MAX_HP){playerHealth++;questNotice("ONE HEALTH RESTORED");}
  else questNotice("HEALTH FULL");
  break;
 case PROP_PURIFYING_FOUNTAIN:
  if(townEffects.special_flags&ITEM_NOMANA){questNotice("NO MANA");break;}
  if(magicMana<PLAYER_MAX_MANA){
   magicMana+=64;if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;
   questNotice("ONE MANA RESTORED");
  }else questNotice("MANA FULL");
  break;
 case PROP_MURKY_FOUNTAIN:{
  unsigned ticks=1584;
  for(unsigned i=0;i<2*((lootDepth()+3)/4);i++)ticks+=ticks>>3;
  magicInfra=ticks;questNotice("INFRAVISION GRANTED");break;
 }
 case PROP_TEAR_FOUNTAIN:{
  unsigned sub=lootRoll(&seed,4),add;
  do add=lootRoll(&seed,4);while(add==sub);
  fountainStat(sub,-1);fountainStat(add,1);questNotice("ONE STAT -1, ANOTHER +1");break;
 }
 default:{
  portItemDepth=lootDepth();
  Item it=p->kind==PROP_BOOKSTAND?environmentBook(seed):environmentGear(p->kind==PROP_ARMOR_STAND,seed);
  /* Leave the same reserved ground slot and record headroom as regular
   * chests. A failed attempt never consumes this object or rerolls it. */
  int n=0;for(int j=1;j<DROP_LIMIT;j++)if(!dungeonDrops[j].kind)n++;
  int record=townFreeDropRecord();
  if(n<2||record<0||record>=TOWN_ITEM_POOL-4||!item_valid(&it)||!lateNearDrop(&it,p->x,p->z)){
   questNotice("NO DROP SPACE");return 1;
  }
  questNotice(p->kind==PROP_BOOKSTAND?"BOOKSTAND":p->kind==PROP_ARMOR_STAND?"ARMOR STAND":"WEAPON RACK");break;
 }
 }
 if(p->kind>=PROP_MURKY_FOUNTAIN){spentProps|=1u<<index;floorCached=0;}
 audioPlay(p->kind>=PROP_BOOKSTAND?AUDIO_PROP_OPEN:AUDIO_ITEM,AUDIO_WORLD);
 return 1;
}
