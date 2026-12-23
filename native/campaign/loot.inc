/* Stable loot streams are separate from combat RNG. The set levels inherit
 * their entrance's depth, even if a deeper floor has already been visited. */
static ROM_CODE unsigned lootDepth(void){
 return dungeonFloorNumber==16?2:dungeonFloorNumber==17?6:dungeonFloorNumber==18?3:dungeonFloorNumber==19?15:dungeonFloorNumber+1;
}
static ROM_CODE unsigned lootRoll(unsigned *s,unsigned n){
 *s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return *s%n;
}
/* Set map IDs in the source port are King 17, Water 18, Vile 19, Bone 20. */
static ROM_CODE unsigned lootRegion(void){
 return dungeonFloorNumber==16?18:dungeonFloorNumber==17?20:dungeonFloorNumber==18?17:dungeonFloorNumber==19?19:dungeonFloorNumber+1;
}
static ROM_CODE unsigned lootGold(unsigned seed){
 return port_item_gold(seed,portItemDepth+16*campaignDifficulty,dungeonFloorNumber>=12&&dungeonFloorNumber<16);
}
static ROM_CODE unsigned lootKind(unsigned *s,unsigned level,int useful){
 if(useful)return lootRoll(s,2)?ITEM_MANA:ITEM_HEAL;
 return lootRoll(s,100)<=25?item_candidate(*s,level):ITEM_GOLD;
}
/* Keep one ordinary floor slot and four shared Item records available to
 * scripted rewards and player drops. Compact gold and potions use no records. */
static ROM_CODE int lootPlace(int x,int z,unsigned kind,unsigned seed,unsigned level,int retry){
 int slot=-1,freeCount=0;
 for(int i=1;i<DROP_LIMIT;i++)if(!dungeonDrops[i].kind){if(slot<0)slot=i;freeCount++;}
 int record=-1;
 if(kind!=ITEM_GOLD&&kind!=ITEM_HEAL&&kind!=ITEM_MANA){
  record=townFreeDropRecord();
  if(record<0||record>=TOWN_ITEM_POOL-4){if(retry)return 0;kind=ITEM_GOLD;}
 }
 if(kind==ITEM_GOLD){
  for(int i=1;i<DROP_LIMIT;i++){
   DungeonDrop*d=&dungeonDrops[i];
   if(d->kind!=GOLD||distanceSq(x,z,d->x,d->z)>256*256||!terrainPath(x,z,d->x,d->z,40))continue;
   unsigned amount=lootGold(seed);
   if(d->amount+amount<=5000){d->amount+=amount;return 1;}
  }
 }
 if(freeCount<2)return 0;
 for(int r=0;r<=3;r++)for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
  if(absi(dx)!=r&&absi(dz)!=r)continue;
  int xx=x+dx*256,zz=z+dz*256;
  if(!canStand(xx,zz)||propBlocks(xx,zz,40)||!terrainPath(x,z,xx,zz,40))continue;
  int free=1;
  for(int i=0;i<DROP_LIMIT;i++)if(dungeonDrops[i].kind&&distanceSq(xx,zz,dungeonDrops[i].x,dungeonDrops[i].z)<128*128){free=0;break;}
  if(!free)continue;
  DungeonDrop drop={xx,zz,1,GOLD,0};
  if(kind==ITEM_GOLD)drop.amount=lootGold(seed);
  else if(kind==ITEM_HEAL||kind==ITEM_MANA)drop.kind=kind==ITEM_HEAL?HEALTH_POTION:MANA_POTION;
  else{
   Item it=item_create_level(kind,seed,level);item_generate_magic(&it,level,0);
   if(!item_valid(&it))return 0;
   townDropItems[record]=it;drop.kind=8+record;
  }
  dungeonDrops[slot]=drop;dungeonDropCount++;return 1;
 }
 return 0;
}
/* The port has one chest size. Mirror objects.c's small-chest and sarcophagus
 * rolls, treating breakable crates as barrels. Non-loot rolls leave no item. */
static ROM_CODE int lootContainer(unsigned index){
 const WorldProp*p=&worldProps[index];
 unsigned id=(p->x>>8)+(p->z>>8)*80+index*6400+p->kind*409600;
 unsigned s=dungeonSeed^(id*0x9e3779b9u);if(!s)s=1;
 int useful;
 if(p->kind==PROP_CHEST){
  if(!lootRoll(&s,2))return 1;
  useful=!lootRoll(&s,8);
 }else{
  if(lootRoll(&s,10)>=(p->kind==PROP_COFFIN?3u:2u))return 1;
  useful=p->kind!=PROP_COFFIN&&!lootRoll(&s,3);
 }
 portItemDepth=lootDepth();unsigned level=2*portItemDepth;
 unsigned seed=item_seed(campaignSeed^((index+1)*0x9e3779b9u)^lootRegion());
 return lootPlace(p->x,p->z,lootKind(&s,level,useful),seed,level,1);
}
static ROM_CODE void recordDungeonKill(int index){
 if(inTown)return;
 const Enemy*m=&enemies[index];unsigned type=m->type;
 /* Scripted rewards own these kills. */
 if(type==CAMPAIGN_MONSTER_SKELETON_KING||type==CAMPAIGN_MONSTER_THE_BUTCHER||
    type==CAMPAIGN_MONSTER_THE_DARK_LORD||type==CAMPAIGN_MONSTER_GHARBAD_THE_WEAK||
    type==CAMPAIGN_MONSTER_ZHAR_THE_MAD||type==CAMPAIGN_MONSTER_WARLORD_OF_BLOOD)return;
 /* Preserve the source's stable identity formula using this port's actor IDs. */
 unsigned seed=item_seed(campaignSeed^(lootRegion()*0x9e3779b9u)^(index*0x45d9f3bu)^(type*0x85ebca6bu));
 #ifdef CAMPAIGN_UNIQUES
 if(type<UNIQUE_FIRST||type>=MEMBER_FIRST)
 #endif
  if(item_seed(seed)%100>40)return;
 unsigned bonus=15*campaignDifficulty,base=monsterTypes[type].level,level=base+bonus;
 /* The named bodies use their raw MData level for affixes. Lazarus and
  * his guards have no authored unique level, so the bonus applies twice. */
 if(type>=CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS&&type<=CAMPAIGN_MONSTER_BLACKJADE){
  base=monsterTypes[type==CAMPAIGN_MONSTER_ARCH_BISHOP_LAZARUS?CAMPAIGN_MONSTER_ADVOCATE:CAMPAIGN_MONSTER_HELL_SPAWN].level;
  level+=bonus;
 }else if(type==CAMPAIGN_MONSTER_SNOTSPILL)base=monsterTypes[CAMPAIGN_MONSTER_DARK_ONE_7].level;
 else if(type==CAMPAIGN_MONSTER_LACHDANAN)base=monsterTypes[CAMPAIGN_MONSTER_BLOOD_KNIGHT].level;
 unsigned kind=item_seed(seed^0x21u)%100>25?ITEM_GOLD:item_candidate(seed^0x51u,level);
 portItemDepth=lootDepth();
 lootPlace(m->x,m->z,kind,seed,base,0);
}
