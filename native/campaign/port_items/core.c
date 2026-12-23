#include "src/adapter.h"
#include "src/spells.h"
#include "generated/item_catalog.inc"
#include "generated/item_defs.inc"
const SpellDef spell_defs[SPELL_MAX+1]={
 [0]={"EMPTY",0,0,0,0,0,0,0,0,0,0},
 [1]={"FIREBOLT",6,1,3,15,1,2,0,1,40,80},[2]={"HEALING",5,3,1,17,1,1,1,1,20,40},
 [3]={"LIGHTNING",10,1,6,20,4,3,0,3,20,60},[4]={"FLASH",30,2,16,33,5,3,0,4,20,40},
 [6]={"FIRE WALL",28,2,16,27,3,2,0,2,8,16},
 [7]={"TOWN PORTAL",35,3,18,20,3,1,0,3,8,12},
 [9]={"INFRAVISION",40,5,20,36,0,0,0,0,0,0},
 [8]={"STONE CURSE",60,3,40,51,6,1,0,5,8,16},
 [10]={"PHASING",12,2,4,39,7,1,0,6,40,80},[11]={"MANA SHIELD",33,0,33,25,6,1,0,5,4,10},
 [12]={"FIREBALL",16,1,10,48,8,2,0,7,40,80},[13]={"GUARDIAN",50,2,30,61,9,2,0,8,16,32},
 [14]={"CHAIN LIGHTNING",30,1,18,54,8,3,0,7,20,60},[15]={"FLAME WAVE",35,3,20,54,9,2,0,8,20,40},
 [18]={"NOVA",60,3,35,87,0,3,0,10,16,32},[20]={"INFERNO",11,1,6,20,3,2,0,2,20,40},
 [21]={"GOLEM",100,6,60,81,11,0,0,9,16,32},
 [23]={"TELEPORT",35,3,15,105,14,1,0,12,16,32},[24]={"APOCALYPSE",150,6,90,149,0,0,0,15,8,12},
 [29]={"ELEMENTAL",35,2,20,68,8,2,0,6,20,60},[30]={"CHARGED BOLT",6,1,6,25,1,3,0,1,40,80},
 [31]={"HOLY BOLT",7,1,3,20,1,1,0,1,40,80},[32]={"RESURRECT",20,0,20,30,0,1,1,5,4,10},
 [33]={"TELEKINESIS",15,2,8,33,2,1,0,2,20,40},[34]={"HEAL OTHER",5,3,1,17,1,1,1,1,20,40},
 [35]={"BLOOD STAR",25,2,14,70,14,1,0,13,20,60},[36]={"BONE SPIRIT",24,1,12,34,9,1,0,7,20,60}
};
unsigned portItemDepth;
static unsigned game_dungeon_depth(void){return portItemDepth;}
#define coop_active 0
static unsigned game_spell_requirement(unsigned s){return spell_defs[s].magic;}
int game_spell_supported(unsigned s){return s>0&&s<=SPELL_MAX&&spell_defs[s].name!=0;}
unsigned game_spell_staff(uint32_t seed,unsigned level,int multiplayer){
 unsigned depth=level/2;if(!depth)depth=1;unsigned roll=seed%(SPELL_MAX+1)+1,s=0;
 /* GetStaffSpell walks native IDs, skipping the two co-op spells in solo. */
 while(roll){s=s%SPELL_MAX+1;if(spell_defs[s].staff_level&&spell_defs[s].staff_level<=depth&&(multiplayer||(s!=SPELL_RESURRECT&&s!=SPELL_HEAL_OTHER)))roll--;}
 return s;
}
unsigned game_spell_book(uint32_t seed,unsigned depth){
 unsigned count=0;for(unsigned s=1;s<=SPELL_MAX;s++)if(spell_defs[s].book&&spell_defs[s].book<=depth)count++;
 if(!count)return 1;unsigned pick=seed%count;
 for(unsigned s=1;s<=SPELL_MAX;s++)if(spell_defs[s].book&&spell_defs[s].book<=depth){if(!pick--)return s;}return 1;
}
static const char *game_spell_name(unsigned s){return game_spell_supported(s)?spell_defs[s].name:"EMPTY";}
int item_is_spell(const Item *it){return it->kind==ITEM_BOOK_FIRE||it->kind==ITEM_BOOK_HEAL;}
int item_is_staff(const Item *it){const BaseItemDef *base=item_base(it->kind);return base&&base->type==10;}
unsigned item_spell(const Item *it){return item_is_spell(it)?(it->flags?it->flags&127:it->kind-ITEM_BOOK_FIRE+1):item_is_staff(it)?it->flags&63:0;}
int item_scroll(const Item *it){return item_is_spell(it)&&(it->flags&128);}
unsigned item_magic(const Item *it){
 if(it->kind>=ITEM_COUNT)return 255;unsigned s=item_spell(it);
 if(item_unique(it))return item_defs[it->kind].magic;
 if(item_is_spell(it)&&game_spell_supported(s))return item_scroll(it)?spell_defs[s].magic:game_spell_requirement(s);
 if(item_is_staff(it)&&game_spell_supported(s))return it->flags&128?20:spell_defs[s].magic;
 return item_defs[it->kind].magic;
}
int item_valid(const Item *it){
 unsigned original=item_original_durability(it),physical=(it->flags&ITEM_PHYSICAL)&&!item_is_spell(it);
 const BaseItemDef *base=item_base(it->kind);
 if(it->reserved||(physical&&(!base||base->type<1||base->type>10||!original))||(!physical&&it->wear_loss&&(!original||original==ITEM_INDESTRUCTIBLE||it->wear_loss>=original)))return 0;
 if(physical&&(!item_max_durability(it)||(item_max_durability(it)==ITEM_INDESTRUCTIBLE&&original!=ITEM_INDESTRUCTIBLE)||(((base->type>=1&&base->type<=4)||base->type==10)&&item_weapon_high(it)<item_weapon_low(it))))return 0;
 if(it->kind<1||it->kind>=ITEM_COUNT||!item_enchant_valid(it)||item_durability(it)>item_max_durability(it)||(item_max_durability(it)==ITEM_INDESTRUCTIBLE&&item_durability(it)!=ITEM_INDESTRUCTIBLE))return 0;
 unsigned s=item_spell(it);
 if(item_is_staff(it)){
  if(item_unique(it)){
   unsigned spell=0,max=0;for(unsigned p=0;p<item_power_count(it);p++){ItemPower a=item_power_at(it,p);if(a.power==66){spell=a.low;max=a.high;}}
   return (it->flags&~ITEM_PHYSICAL)==spell&&it->max_charges<=max&&it->charges<=it->max_charges&&(!spell||game_spell_supported(spell));
  }
  if((it->flags&128)&&it->enchant)return 0;
  if(!(it->flags&~ITEM_PHYSICAL))return !it->charges&&!it->max_charges;
  if(!game_spell_supported(s)||!spell_defs[s].staff_level||it->charges>it->max_charges||it->max_charges>spell_defs[s].staff_max*item_charge_multiplier(it))return 0;
  return !(it->flags&128)||(it->kind==ITEM_STAFF&&s==SPELL_CHARGED&&it->max_charges<=40);
 }
 if(physical)return it->flags==ITEM_PHYSICAL||(base->type>=5&&base->type<=9&&it->flags==(ITEM_PHYSICAL|ITEM_PHYSICAL_NEGATIVE)&&it->charges);
 if(it->charges)return 0;
 return !it->flags||(item_is_spell(it)&&game_spell_supported(s)&&(item_scroll(it)||spell_defs[s].book));
}
uint32_t item_seed(uint32_t s){s^=s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;return s^(s>>16);}
/* Zero-weight entries include quest items and alternate book IDs. The native
 * item factory selects spells, scrolls and charges after the base roll. */
unsigned item_candidate(uint32_t seed,unsigned level){
 unsigned total=0;
 for(unsigned i=1;i<ITEM_COUNT;i++)if(item_defs[i].level<=level)total+=item_defs[i].weight;
 if(!total)return ITEM_GOLD;
 unsigned roll=item_seed(seed)%total;
 for(unsigned i=1;i<ITEM_COUNT;i++)if(item_defs[i].level<=level){
  unsigned w=item_defs[i].weight;if(roll<w)return i;roll-=w;
 }
 return ITEM_GOLD;
}
Item item_create_level(unsigned kind,uint32_t seed,unsigned level){
 if(kind>=ITEM_COUNT)kind=0;const ItemDef *d=&item_defs[kind];
 const BaseItemDef *base=item_base(kind);
 unsigned max_dur=base?base->durability:d->durability;
 unsigned dur=max_dur?max_dur/4+1+item_seed(seed^0x41u)%(max_dur/2):0;
 unsigned flags=kind==ITEM_BOOK_FIRE?game_spell_book(item_seed(seed),game_dungeon_depth()?game_dungeon_depth():1):0;
 if(kind==ITEM_BOOK_FIRE&&(item_seed(seed^0x87u)&3)==0){uint8_t choices[BASE_ITEM_COUNT];unsigned count=0;for(unsigned i=0;i<BASE_ITEM_COUNT;i++){const BaseItemDef *b=&base_item_defs[i];if((b->misc==21||b->misc==22)&&b->min_level<=2*game_dungeon_depth()&&game_spell_supported(b->spell))choices[count++]=b->spell;}if(count)flags=128|choices[item_seed(seed^0x99u)%count];}
 Item it={.seed=seed,.kind=(uint8_t)kind,.durability=(uint8_t)dur,.flags=(uint8_t)flags};
 /* Retail 1-in-4 non-spell branch uses regular staff affixes later. */
 if(item_is_staff(&it)&&(item_seed(seed^0x117u)&3)){
  unsigned s=game_spell_staff(item_seed(seed^0x118u),level,coop_active);
  it.flags=s;it.charges=it.max_charges=spell_defs[s].staff_min+item_seed(seed^0x119u)%(spell_defs[s].staff_max-spell_defs[s].staff_min+1);
 }return it;
}
Item item_create(unsigned kind,uint32_t seed){return item_create_level(kind,seed,2*(game_dungeon_depth()?game_dungeon_depth():1));}
void items_init(Inventory *bag,unsigned cls){
 for(unsigned i=0;i<ITEM_SLOTS;i++)bag->items[i]=(Item){.kind=ITEM_EMPTY};
 unsigned kind=cls==1?ITEM_SHORT_BOW:cls==2?ITEM_STAFF:ITEM_SHORT_SWORD;
 bag->items[0]=item_create(kind,1);bag->items[0].durability=item_defs[kind].durability;bag->items[0].pos=PORT_BAG_CELLS+EQUIP_HAND;
 if(cls==2){bag->items[0].flags=128|SPELL_CHARGED;bag->items[0].charges=bag->items[0].max_charges=40;}
 /* Release starter kit contains only the equipped class weapon. */
}
int items_grid(const Inventory *bag,uint8_t grid[PORT_BAG_CELLS]){
 for(unsigned i=0;i<PORT_BAG_CELLS;i++)grid[i]=ITEM_EMPTY;
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item *it=&bag->items[i];if(it->kind==ITEM_EMPTY)continue;
  if(!item_valid(it)||it->pos>=PORT_BAG_CELLS+EQUIP_COUNT)return 0;
  if(it->pos>=PORT_BAG_CELLS)continue;
  unsigned w=item_width(it),h=item_height(it),x=it->pos%10,y=it->pos/10;
  if(x+w>10||y+h>4)return 0;
  for(unsigned dy=0;dy<h;dy++)for(unsigned dx=0;dx<w;dx++){
   unsigned p=(y+dy)*10+x+dx;if(grid[p]!=ITEM_EMPTY)return 0;grid[p]=i;
  }
 }return 1;
}
int items_valid(const Inventory *bag){
 uint8_t grid[40];if(!items_grid(bag,grid))return 0;
 unsigned used=0,twohand=0;
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item *it=&bag->items[i];if(it->kind==ITEM_EMPTY||it->pos<PORT_BAG_CELLS)continue;
  unsigned s=it->pos-PORT_BAG_CELLS;const ItemDef *d=&item_defs[it->kind];
  if((s!=d->slot&&!(d->slot==EQUIP_RING1&&s==EQUIP_RING2))||(used&(1u<<s)))return 0;used|=1u<<s;
  if(item_flags(it)&ITEM_TWOHAND)twohand=1;
 }return !(twohand&&(used&(1u<<EQUIP_SHIELD)));
}
static int place(Inventory *bag,unsigned index){
 Item *it=&bag->items[index];uint8_t grid[40];if(!items_grid(bag,grid))return 0;
 unsigned w=item_width(it),h=item_height(it);
 for(unsigned y=0;y+h<=4;y++)for(unsigned x=0;x+w<=10;x++){
  int ok=1;for(unsigned dy=0;dy<h;dy++)for(unsigned dx=0;dx<w;dx++)if(grid[(y+dy)*10+x+dx]!=ITEM_EMPTY)ok=0;
  if(ok){it->pos=y*10+x;return 1;}
 }
 return 0;
}
int items_add(Inventory *bag,Item it){
 if(!item_valid(&it))return 0;
 for(unsigned i=0;i<ITEM_SLOTS;i++)if(bag->items[i].kind==ITEM_EMPTY){
  it.pos=PORT_BAG_CELLS;bag->items[i]=it;if(place(bag,i))return 1;
  bag->items[i]=(Item){.kind=ITEM_EMPTY};return 0;
 }
 return 0;
}
/* Retail table eligibility, weights and good/evil exclusion; GBA seeded rolls.
 * Only fully supported unique definitions may become candidates. */
#include "src/item_magic_catalog.h"
#include "generated/item_magic_catalog.inc"
int item_power_supported(int power){return (power>=0&&power<=11)||(power>=19&&power<=34)||power==14||power==15||power==16||power==17||power==35||power==36||power==37||power==38||power==39||power==42||power==43||power==53||power==59||power==60||power==58||power==55||power==56||power==61||power==45||power==46||power==57||power==52;}
static unsigned magic_type(const Item *it){
 const BaseItemDef *b=item_base(it->kind);if(!b)return 0;
 switch(b->type){case 1:case 2:case 4:return 0x1000;case 3:return 0x10;case 5:return 0x10000;case 6:case 7:case 8:case 9:return 0x100000;case 10:return 0x100;case 12:case 13:return 1;default:return 0;}
}
/* Unique tag consumes the former reserved bit; no ground/Flash ABI growth. */
int item_unique_supported(unsigned id){return id<ITEM_UNIQUE_COUNT;}
const UniqueItemDef *item_unique(const Item *it){
 unsigned id=(it->enchant&127);if(!(it->enchant&0x4000)||(it->enchant&0x3f80)||!id||id>ITEM_UNIQUE_COUNT)return 0;
 const BaseItemDef *b=item_base(it->kind);const UniqueItemDef *u=&item_uniques[id-1];
 return item_unique_supported(id-1)&&b&&b->unique_base==u->base?u:0;
}
#include "generated/item_art.h"
/* Native cursors change before identification; never alter serialized items. */
unsigned item_sound_kind(const Item *it){if(item_scroll(it))return ITEM_SCROLL_IDENTIFY;const UniqueItemDef *u=item_unique(it);unsigned k=u?unique_sound_kind[u-item_uniques]:255;return k==255?it->kind:k;}
unsigned item_art_index(const Item *it){
 if(item_scroll(it))return ITEM_SCROLL_IDENTIFY;
 const UniqueItemDef *u=item_unique(it);unsigned index=u?unique_art_index[u-item_uniques]:0;
 return index?index:it->kind;
}
/* Cursor dimensions are physical metadata, including before identification. */
static unsigned item_dimension(const Item *it,unsigned axis){
 if(item_scroll(it))return 1;
 const UniqueItemDef *u=item_unique(it);unsigned size=u?unique_art_size[u-item_uniques][axis]:0;
 return size?size:axis?item_defs[it->kind].height:item_defs[it->kind].width;
}
unsigned item_width(const Item *it){return item_dimension(it,0);}
unsigned item_height(const Item *it){return item_dimension(it,1);}
int item_has_power(const Item *it,int power){
 for(unsigned p=0;p<item_power_count(it);p++)if(item_power_at(it,p).power==power)return 1;return 0;
}
unsigned item_strength(const Item *it){return item_has_power(it,65)?0:item_defs[it->kind].strength;}
unsigned item_flags(const Item *it){unsigned f=item_defs[it->kind].flags;return item_has_power(it,68)?f&~ITEM_TWOHAND:f;}
int item_make_unique(Item *it,unsigned id){
 const BaseItemDef *b=item_base(it->kind);if(!item_unique_supported(id)||!b||b->unique_base!=item_uniques[id].base)return 0;
 if(item_is_staff(it))it->flags=it->charges=it->max_charges=0; /* Unique precedes random staff spells in retail. */
 it->enchant=0x4000|(id+1);
 if(item_is_staff(it))for(unsigned p=0;p<item_power_count(it);p++){ItemPower a=item_power_at(it,p);if(a.power==66){it->flags=a.low;it->charges=a.low;it->max_charges=a.high;}}
 item_set_durability(it,item_max_durability(it));return 1;
}
unsigned item_power_count(const Item *it){const UniqueItemDef *u=item_unique(it);return u?u->count:2;}
ItemPower item_power_at(const Item *it,unsigned index){
 const UniqueItemDef *u=item_unique(it);if(u)return index<u->count?u->powers[index]:(ItemPower){-1,0,0};
 const ItemAffix *a=index<2?item_affix(it,index):0;return a?(ItemPower){a->power,a->param1,a->param2}:(ItemPower){-1,0,0};
}
unsigned item_durability(const Item *it){return item_is_staff(it)?(it->durability==255?ITEM_INDESTRUCTIBLE:it->durability):it->durability+((unsigned)it->max_charges<<8);}
void item_set_durability(Item *it,unsigned value){it->durability=(uint8_t)value;if(!item_is_staff(it))it->max_charges=value>>8;}
unsigned item_original_durability(const Item *it){
 if(it->kind>=ITEM_COUNT)return 0;unsigned value=item_defs[it->kind].durability;
 for(unsigned p=0;p<item_power_count(it);p++){
  ItemPower a=item_power_at(it,p);int amount=item_power_value(it,p);
  if(a.power==37)return ITEM_INDESTRUCTIBLE;
  if(a.power==64)value=a.low;
  if(a.power==35)value+=value*amount/100;
  if(a.power==36){value-=value*amount/100;if(!value)value=1;}
 }return value;
}
unsigned item_max_durability(const Item *it){
 if((it->flags&ITEM_PHYSICAL)&&!item_is_spell(it)){unsigned max=item_is_staff(it)?it->wear_loss&255:it->wear_loss;return item_is_staff(it)&&max==255?ITEM_INDESTRUCTIBLE:max;}
 unsigned max=item_original_durability(it);return max==ITEM_INDESTRUCTIBLE?max:max>it->wear_loss?max-it->wear_loss:0;
}
/* Stage64: retail Hidden/Gloomy/Weird modify physical item fields, not affixes.
 * Legacy wear_loss records remain untouched until the first physical change.
 * With flags bit6 set, non-staff wear_loss=max durability, charges=base AC or
 * maximum damage. Tagged non-staff armor uses flags bit7 for a negative AC;
 * charges holds its magnitude, including unique AC curses. Staff bit7 remains
 * the starter-staff flag. Staff wear_loss packs max durability/base maximum damage;
 * charges, max_charges and spell bits remain independent. No record growth.
 * Existing byte combat/staff storage bounds are saturated, never wrapped into
 * zero damage or the staff255 indestructible sentinel. */
static unsigned item_physical_type(const Item *it){const BaseItemDef *b=item_base(it->kind);return b?b->type:0;}
static int item_physical_weapon(unsigned type){return (type>=1&&type<=4)||type==10;}
/* SETAC/AC_CURSE/SETDAM are generated physical fields in retail; they apply
 * even before identification. Affix percentages remain identification-gated. */
static int item_native_ac(const Item *it){
 if(it->kind>=ITEM_COUNT)return 0;
 const ItemDef *d=&item_defs[it->kind];int ac=d->ac_low+item_seed(it->seed)%(d->ac_high-d->ac_low+1);
 const UniqueItemDef *u=item_unique(it);
 if(u){for(unsigned i=0;i<u->count;i++){
  if(u->powers[i].power==75)ac=item_power_value(it,i);
  if(u->powers[i].power==79)ac-=item_power_value(it,i);
 }}
 return ac;
}
static unsigned item_native_weapon(const Item *it,unsigned high){
 if(it->kind>=ITEM_COUNT)return 0;
 unsigned damage=high?item_defs[it->kind].high:item_defs[it->kind].low;
 const UniqueItemDef *u=item_unique(it);
 if(u)for(unsigned i=0;i<u->count;i++)if(u->powers[i].power==63)damage=high?u->powers[i].high:u->powers[i].low;
 return damage;
}
unsigned item_weapon_low(const Item *it){return item_native_weapon(it,0);}
unsigned item_weapon_high(const Item *it){
 if((it->flags&ITEM_PHYSICAL)&&item_physical_weapon(item_physical_type(it)))return item_is_staff(it)?it->wear_loss>>8:it->charges;
 return item_native_weapon(it,1);
}
int item_ac(const Item *it){
 unsigned type=item_physical_type(it);
 int ac=(it->flags&ITEM_PHYSICAL)&&type>=5&&type<=9?((it->flags&ITEM_PHYSICAL_NEGATIVE)?-(int)it->charges:it->charges):item_native_ac(it);
 int pct=item_bonus(it,2),delta=ac*pct/100;if(pct&&!delta)delta=pct>0?1:-1;
 return ac+delta;
}

/* Drop durability is rolled after bonuses, as retail SetupAllItems/ItemRndDur. */
static void item_apply_durability(Item *it){
 unsigned max=item_max_durability(it);
 for(unsigned p=0;p<item_power_count(it);p++)if(item_power_at(it,p).power>=35&&item_power_at(it,p).power<=37){
  item_set_durability(it,max==ITEM_INDESTRUCTIBLE?max:max/4+1+item_seed(it->seed^0x41u)%(max/2?max/2:1));return;
 }
}
const ItemAffix *item_affix(const Item *it,unsigned suffix){
 if(it->enchant&0x4000)return 0;unsigned n=(it->enchant>>(suffix?7:0))&127;
 return n&&n<=(suffix?ITEM_SUFFIX_COUNT:ITEM_PREFIX_COUNT)?(suffix?item_suffixes:item_prefixes)+n-1:0;
}
int item_enchant_valid(const Item *it){
 if(!it->enchant)return 1;
 if(it->enchant&0x4000)return item_unique(it)!=0;
 if(!(it->enchant&0x3fff)||!magic_type(it))return 0;
 if(item_is_staff(it)&&item_spell(it)&&(it->enchant&0x3f80))return 0; /* Spell staves only take a prefix. */
 unsigned alignment=0;
 for(unsigned s=0;s<2;s++){
  unsigned id=(it->enchant>>(s?7:0))&127;const ItemAffix *a=item_affix(it,s);
  if(!id)continue;
  if(!a||!item_power_supported(a->power)||!(a->types&magic_type(it)))return 0;
  if(a->power==15&&(!item_is_staff(it)||!item_spell(it)||(it->flags&128)))return 0;
  alignment|=a->alignment;
 }return alignment!=17; /* GOE_GOOD | GOE_EVIL */
}
int item_unidentified(const Item *it){return (it->enchant&0x3fff)&&!(it->enchant&0x8000);}
static unsigned magic_roll(uint32_t *state,unsigned n){*state=item_seed(*state+0x9e3779b9u);return n?*state%n:0;}
static unsigned pick_affix(const Item *it,unsigned suffix,unsigned low,unsigned high,unsigned good,unsigned alignment,uint32_t *state){
 const ItemAffix *rows=suffix?item_suffixes:item_prefixes;unsigned count=suffix?ITEM_SUFFIX_COUNT:ITEM_PREFIX_COUNT,total=0,type=magic_type(it);
 for(unsigned pass=0;pass<2;pass++){
  unsigned pick=pass?magic_roll(state,total):0;if(pass&&!total)return 0;
  for(unsigned i=0;i<count;i++){
   const ItemAffix *a=&rows[i];
   if(!item_power_supported(a->power)||!(a->types&type)||a->min_level<low||a->min_level>high||(good&&!a->good)||((alignment|a->alignment)==17))continue;
   if(a->power==15&&!item_spell(it))continue;
   unsigned weight=1+(!suffix&&a->double_weight);
   if(!pass)total+=weight;else if(pick<weight)return i+1;else pick-=weight;
  }
 }return 0;
}
static void generate_magic(Item *it,unsigned level,int only_good,unsigned uniqueThreshold){
 if(!magic_type(it)||it->enchant||(item_is_staff(it)&&(it->flags&128)))return;
 uint32_t state=it->seed^0xd1ab109u;unsigned type=magic_type(it);
 if(!only_good&&type!=1&&type!=0x100&&magic_roll(&state,100)>10&&magic_roll(&state,100)>level)return;
 /* Retail candidate filtering and highest eligible ID; quest-only rows0..8
  * never appear in the random pool. GBA permits repeat uniques, as multiplayer. */
 if(magic_roll(&state,100)<=uniqueThreshold){
  const BaseItemDef *b=item_base(it->kind);int chosen=-1;
  for(unsigned i=9;i<ITEM_UNIQUE_COUNT;i++)if(item_unique_supported(i)&&item_uniques[i].base==b->unique_base&&item_uniques[i].min_level<=level)chosen=i;
  if(chosen>=0&&item_make_unique(it,(unsigned)chosen))return;
 }
 if(type==0x100&&item_spell(it)){
  if(only_good||magic_roll(&state,10)==0){
   it->enchant=pick_affix(it,0,0,level,only_good,0,&state);
   unsigned multiplier=item_charge_multiplier(it);it->charges*=multiplier;it->max_charges*=multiplier;
  }return;
 }
 unsigned pre=magic_roll(&state,4),post=magic_roll(&state,3);
 if(pre&& !post){if(magic_roll(&state,2))post=1;else pre=0;}
 unsigned good=only_good||magic_roll(&state,3)!=0,low=level/2,alignment=0;if(low>25)low=25;
 if(!pre){unsigned id=pick_affix(it,0,low,level,good,0,&state);it->enchant=id;if(id)alignment=item_prefixes[id-1].alignment;}
 if(post)it->enchant|=pick_affix(it,1,low,level,good,alignment,&state)<<7;
 item_apply_durability(it);
}
void item_generate_magic(Item *it,unsigned level,int only_good){
 generate_magic(it,level,only_good,1);
}
/* Quest kills use the GBA port's RndUItem. Roll once per eligible base,
 * including the four book aliases. Gharbad always grants a good mace. */
Item port_quest_loot(unsigned q,unsigned seed,unsigned level,unsigned baseLevel){
 unsigned tickets=0,pick=0,kind=ITEM_EMPTY;
 for(unsigned pass=0;pass<2;pass++){
  if(pass){
   if(!tickets)break;
   pick=item_seed(q==2?seed:seed^0x51u)%tickets;
  }
  if(q==2){
   for(unsigned k=1;k<ITEM_COUNT;k++){
    const BaseItemDef*b=item_base(k);
    if(!item_defs[k].weight||!b||b->type!=item_base(ITEM_MACE)->type||b->min_level>8)continue;
    if(!pass)tickets++;else if(!pick--){kind=k;break;}
   }
  }else for(unsigned row=0;row<BASE_ITEM_COUNT;row++){
   const BaseItemDef*b=&base_item_defs[row];
   if(b->misc!=24&&(!b->drop_rate||b->min_level>level||!b->type||b->type==11||b->type==14))continue;
   if(b->spell==SPELL_RESURRECT||b->spell==SPELL_HEAL_OTHER)continue;
   unsigned k=ITEM_BOOK_FIRE;
   if(b->misc!=24){
    for(k=1;k<ITEM_COUNT;k++)if(item_defs[k].weight&&item_base(k)==b)break;
    if(k==ITEM_COUNT)continue;
   }
   if(!pass)tickets++;else if(!pick--){kind=k;break;}
  }
 }
 if(kind==ITEM_EMPTY)kind=q==2?ITEM_MACE:ITEM_SHORT_SWORD;
 unsigned strength=q==2?8:baseLevel+4;
 Item it=item_create_level(kind,seed,strength);
 if(item_is_spell(&it))it.flags=game_spell_book(item_seed(seed),baseLevel/2?baseLevel/2:1);
 else generate_magic(&it,strength,1,q==2?1:15);
 return it;
}
int item_power_value(const Item *it,unsigned index){
 ItemPower a=item_power_at(it,index);if(a.power<0)return 0;
 int value=a.low;if(a.high>=a.low)value+=(int)(item_seed(it->seed^(item_unique(it)?0x771ab1u+index*0x9e3779b9u:index?0x5aff1u:0x9aff1u))%(unsigned)(a.high-a.low+1));
 int p=a.power;return p==1||p==3||p==5||p==7||p==20||p==22||p==24||p==26||p==28||p==30||p==32||p==34||p==39?-value:value;
}
int item_affix_value(const Item *it,unsigned suffix){return item_affix(it,suffix)?item_power_value(it,suffix):0;}
int item_affix_secondary(const Item *it,unsigned suffix){
 const ItemAffix *a=item_affix(it,suffix);if(!a|| (a->power!=4&&a->power!=5))return 0;
 static const uint8_t thresholds[]={20,36,51,66,81,96,111,126,151};
 static const uint8_t low[]={1,6,11,16,21,31,41,51,76},high[]={5,10,15,20,30,40,50,75,100};
 unsigned index=0;if(a->power==5)index=a->param1==50;else for(unsigned i=0;i<9;i++)if(a->param1==thresholds[i])index=i;
 int value=low[index]+item_seed(it->seed^(suffix?0x52b17u:0x92b17u))%(high[index]-low[index]+1);return a->power==5?-value:value;
}
int item_bonus(const Item *it,unsigned category){
 if(!it->enchant||item_unidentified(it)||!item_enchant_valid(it))return 0;int total=0;
 for(unsigned s=0;s<item_power_count(it);s++){ItemPower a=item_power_at(it,s);int p=a.power,value=item_power_value(it,s),match=0;
  if(category==0)match=p>=2&&p<=5;
  else if(category==1)match=p==61;
  else if(category==2)match=p==6||p==7;
  else if(category>=3&&category<=6)match=p==19+2*(int)(category-3)||p==20+2*(int)(category-3)||p==27||p==28;
  else if(category==7)match=p==31||p==32;
  else if(category==8)match=p==33||p==34;
  else if(category==9){match=p==0||p==1;if(p==4||p==5)total+=item_affix_secondary(it,s);}
  else if(category>=10&&category<=12)match=p==(int)category-2||p==11;
  else if(category==13)match=p==29||p==30;
  else if(category==14)match=p==55;
  else if(category==15)match=p==56;
  else if(category==16)match=p==58;
  else if(category==17){if(p==53)total=1;}
  else if(category==18)match=p==59;
  else if(category==19){if(p==60)total=1;}
  else if(category==20)match=p==14;
  else if(category==21)match=p==38||p==39;
  if(match){if(category==14||category==15||category==16||category==18){if(value>total)total=value;}else total+=value;}
 }return total;
}
void item_name(const Item *it,char out[64]){
 if(item_is_spell(it)){
  unsigned n=0;const char *parts[2]={item_scroll(it)?"SCROLL OF ":"BOOK OF ",game_spell_name(item_spell(it))};
  for(unsigned i=0;i<2;i++)for(const char *p=parts[i];*p&&n<63;p++)out[n++]=*p;
  out[n]=0;return;
 }
 unsigned n=0;const char *pieces[5]={0,item_defs[it->kind].name,0,0,0};
 const ItemAffix *pre=item_affix(it,0),*suf=item_affix(it,1);
 if(!item_unidentified(it)){if(pre){pieces[0]=pre->name;pieces[1]=" ";pieces[2]=item_defs[it->kind].name;}if(suf){pieces[3]=" OF ";pieces[4]=suf->name;}}
 const UniqueItemDef *unique=item_unique(it);if(unique&&!item_unidentified(it)){for(unsigned i=0;i<5;i++)pieces[i]=0;pieces[0]=unique->name;}
 for(unsigned i=0;i<5;i++)if(pieces[i])for(const char *s=pieces[i];*s&&n<63;s++){char c=*s;if(c=='\'')continue;out[n++]=c>='a'&&c<='z'?c-32:c;}
 out[n]=0;
}
/* Physical charges are rolled once, independent of identification. */
unsigned item_charge_multiplier(const Item *it){
 const ItemAffix *a=item_affix(it,0);
 return item_is_staff(it)&&item_spell(it)&&a&&a->power==15?(unsigned)a->param1:1;
}
/* Native GetItemBonus for stores does not run unique selection. */
void item_generate_store_magic(Item *it,unsigned low,unsigned high){
 if(!magic_type(it)||it->enchant)return;
 uint32_t state=it->seed^0x570aeu;
 if(item_is_staff(it)&&item_spell(it)){
  it->enchant=pick_affix(it,0,0,high,1,0,&state);
  unsigned m=item_charge_multiplier(it);it->charges*=m;it->max_charges*=m;
 }else{
  unsigned pre=magic_roll(&state,4),post=magic_roll(&state,3),alignment=0;
  if(pre&&!post){if(magic_roll(&state,2))post=1;else pre=0;}
  if(!pre){unsigned id=pick_affix(it,0,low,high,1,0,&state);it->enchant=id;if(id)alignment=item_prefixes[id-1].alignment;}
  if(post)it->enchant|=pick_affix(it,1,low,high,1,alignment,&state)<<7;
 }
 if(it->enchant)it->enchant|=0x8000;
 item_set_durability(it,item_max_durability(it));
}
int port_item_equip(Inventory *bag,unsigned index,unsigned strength,unsigned magic,unsigned dexterity){
 if(index>=ITEM_SLOTS||!item_valid(&bag->items[index]))return INV_REQUIREMENTS;Item it=bag->items[index];const ItemDef*d=&item_defs[it.kind];if(item_base(it.kind)->item_class==5||d->slot>=EQUIP_COUNT)return INV_REQUIREMENTS;
 Inventory staged=(*bag);
 if(it.pos>=PORT_BAG_CELLS){if(!place(&staged,index))return INV_FULL;}
 else{
  if(strength<item_strength(&it)||magic<item_magic(&it)||dexterity<d->dexterity)return INV_REQUIREMENTS;
  unsigned slot=d->slot;
  if(slot==EQUIP_RING1){
   unsigned occupied=0;
   for(unsigned i=0;i<ITEM_SLOTS;i++)if(staged.items[i].kind<ITEM_COUNT&&staged.items[i].pos==PORT_BAG_CELLS+EQUIP_RING1)occupied=1;
   if(occupied){slot=EQUIP_RING2;for(unsigned i=0;i<ITEM_SLOTS;i++)if(staged.items[i].kind<ITEM_COUNT&&staged.items[i].pos==PORT_BAG_CELLS+EQUIP_RING2){slot=EQUIP_RING1;break;}}
  }
  staged.items[index].pos=PORT_BAG_CELLS+slot;
  for(unsigned i=0;i<ITEM_SLOTS;i++)if(i!=index){
   Item *old=&staged.items[i];if(old->kind>=ITEM_COUNT||old->pos<PORT_BAG_CELLS)continue;
   if(old->pos==PORT_BAG_CELLS+slot||((item_flags(&it)&ITEM_TWOHAND)&&old->pos==PORT_BAG_CELLS+EQUIP_SHIELD)||(slot==EQUIP_SHIELD&&(item_flags(old)&ITEM_TWOHAND))){
    if(!place(&staged,i))return INV_FULL;
   }
  }
 }
 if(!items_valid(&staged))return INV_FULL;
 *bag=staged;return INV_OK;
}

typedef struct {unsigned char strength,magic,dexterity,vitality;unsigned max_hp_q6,max_mana_q6;} HeroProgress;
static int clamp_stat(int value){return value<0?0:value;}
static unsigned resolve_equipment(const Inventory *bag,int stats[4]){
 const Item *slots[EQUIP_COUNT]={0};unsigned mask=0;
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item *it=&bag->items[i];if(it->kind>=ITEM_COUNT||it->pos<PORT_BAG_CELLS||it->pos>=PORT_BAG_CELLS+EQUIP_COUNT||(item_defs[it->kind].durability&&!item_durability(it)))continue;
  unsigned slot=it->pos-PORT_BAG_CELLS;slots[slot]=it;mask|=1u<<slot;
  for(unsigned s=0;s<4;s++)stats[s]+=item_bonus(it,3+s);
 }
 /* Native CalcSelfItems: start with every equipped item, monotonically remove
  * unusable items and their bonuses. A removed item stays removed this pass. */
 unsigned changed;
 do{changed=0;for(unsigned slot=0;slot<EQUIP_COUNT;slot++)if(mask&(1u<<slot)){
  const Item *it=slots[slot];const ItemDef *d=&item_defs[it->kind];
  if(stats[0]<(int)item_strength(it)||stats[1]<(int)item_magic(it)||stats[2]<d->dexterity){
   mask&=~(1u<<slot);changed=1;for(unsigned s=0;s<4;s++)stats[s]-=item_bonus(it,3+s);
  }
 }}while(changed);
 return mask;
}
unsigned item_equipment_mask(const Inventory *bag,unsigned strength,unsigned magic,unsigned dexterity){int stats[4]={(int)strength,(int)magic,(int)dexterity,0};return resolve_equipment(bag,stats);}
static void item_build_effects_uncached(const HeroProgress *base,const Inventory *bag,unsigned cls,ItemEffects *out){
 *out=(ItemEffects){0};int stats[4]={base->strength,base->magic,base->dexterity,base->vitality};
 out->usable=resolve_equipment(bag,stats);int life=0,mana=0,light=10,resist[3]={0};out->weapon_low=out->weapon_high=1;
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item *it=&bag->items[i];if(it->kind>=ITEM_COUNT||it->pos<PORT_BAG_CELLS||it->pos>=PORT_BAG_CELLS+EQUIP_COUNT||!(out->usable&(1u<<(it->pos-PORT_BAG_CELLS))))continue;
  if(!item_unidentified(it))for(unsigned p=0;p<item_power_count(it);p++){
   ItemPower a=item_power_at(it,p);
   if(a.power==52)out->special_flags|=ITEM_HALF_TRAP;
   if(a.power==74)out->special_flags|=ITEM_INFRA;
   if(a.power==45)out->special_flags|=ITEM_THORNS;
   if(a.power==46)out->special_flags|=ITEM_NOMANA;
   if(a.power==70)out->special_flags|=ITEM_ZERORES;
   if(a.power==73)out->combat_flags|=128;
   if(a.power==72)out->special_flags|=ITEM_DRAIN;
   if(a.power==69)out->special_flags|=ITEM_DEMON;
   if(a.power==62)out->special_flags|=ITEM_RANDOM_ARROW;
   if(a.power==57)out->armor_pierce+=item_power_value(it,p);
   unsigned e=(a.power==17||a.power==43)?2:0;
   uint16_t *range=(a.power==16||a.power==17)?out->melee_element:(a.power==42||a.power==43)?out->arrow_element:0;
   if(range){range[e]+=a.low;range[e+1]+=a.high;}
   /* Flamedart sets FIRE_ARROWS then FIREDAM in the same native fire range. */
   if((item_flags(it)&ITEM_BOW)&&a.power==16&&item_has_power(it,42)){out->arrow_element[0]+=a.low;out->arrow_element[1]+=a.high;}
  }
  out->spell_bonus+=item_bonus(it,20);light+=item_bonus(it,21);
  out->armor+=item_ac(it);out->damage_percent+=item_bonus(it,0);out->damage_flat+=item_bonus(it,1);out->to_hit+=item_bonus(it,9);out->damage_taken+=item_bonus(it,13);
  unsigned speed=item_bonus(it,16);if(speed>(out->combat_flags&7))out->combat_flags=(out->combat_flags&~7u)|speed;
  if(item_bonus(it,17))out->combat_flags|=8;
  unsigned recovery=item_bonus(it,18);if(recovery>((out->combat_flags>>4)&3))out->combat_flags=(out->combat_flags&~48u)|(recovery<<4);
  if(item_bonus(it,19))out->combat_flags|=64;
  unsigned steal=item_bonus(it,14);if(steal>out->mana_steal)out->mana_steal=steal;steal=item_bonus(it,15);if(steal>out->life_steal)out->life_steal=steal;
  life+=item_bonus(it,7);mana+=item_bonus(it,8);for(unsigned e=0;e<3;e++)resist[e]+=item_bonus(it,10+e);
  if(it->pos==PORT_BAG_CELLS+EQUIP_HAND){out->weapon_low=item_weapon_low(it);out->weapon_high=item_weapon_high(it);out->weapon_flags=item_flags(it);}
 }
 if(!(out->usable&(1u<<EQUIP_HAND))&&(out->usable&(1u<<EQUIP_SHIELD)))out->weapon_high=3;
 out->light_radius=light<2?2:light>15?15:light;
 int vit=stats[3]-base->vitality,mag=stats[1]-base->magic;
 /* Arithmetic half for negative rogue bonuses, matching retail's signed >>1. */
 life+=cls==0?2*vit:cls==1?vit+(vit>=0?vit/2:-((-vit+1)/2)):vit;
 mana+=cls==2?2*mag:cls==1?mag+(mag>=0?mag/2:-((-mag+1)/2)):mag;
 int hp=base->max_hp_q6/64+life,mp=base->max_mana_q6/64+mana;
 out->max_hp=hp>0?(hp<32768?hp:32767):1;out->max_mana=mp>0?(mp<32768?mp:32767):0;
 for(unsigned s=0;s<4;s++)out->stats[s]=clamp_stat(stats[s]);
 for(unsigned e=0;e<3;e++)out->resist[e]=(out->special_flags&ITEM_ZERORES)?0:resist[e]>75?75:clamp_stat(resist[e]);
}
void port_item_effects(const Inventory*bag,const unsigned char*stats,unsigned hp,unsigned mana,unsigned cls,ItemEffects*out){HeroProgress base={stats[0],stats[1],stats[2],stats[3],hp,mana};item_build_effects_uncached(&base,bag,cls,out);}

/* Native gold-stack description; this campaign currently uses normal difficulty. */
unsigned port_item_gold(uint32_t seed,unsigned level,int hellTerrain){
 if(!level)level=1;
 unsigned value=5*level+item_seed(seed)%(10*level);
 if(hellTerrain)value+=value>>3;
 return value>5000?5000:value;
}
unsigned item_gold(uint32_t seed){return port_item_gold(seed,portItemDepth,portItemDepth>=13&&portItemDepth<=16);}
unsigned item_gold_amount(const Item *it){return it->flags&1?it->enchant:item_gold(it->seed);}
