/* Run with a campaign ROM and its symbol map. Link with libmgba and
 * campaign/port_items/core.c to create valid native affix fixtures.
 * The fixture changes the cursor and adds gear. Transactions use actual
 * A/B/L/R input and are checked before leaving the inventory screen. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
#include <stddef.h>
static unsigned inv,fx_base,beltBase;
static void set_item(int index,Item it){
 const unsigned char*p=(const unsigned char*)&it;
 for(int i=0;i<sizeof(Item);i++)c->busWrite8(c,inv+index*sizeof(Item)+i,p[i]);
}
static Item get_item(int index){
 Item it;unsigned char*p=(unsigned char*)&it;
 for(int i=0;i<sizeof(Item);i++)p[i]=c->busRead8(c,inv+index*sizeof(Item)+i);return it;
}
static ItemEffects effects(void){
 ItemEffects e;unsigned char*p=(unsigned char*)&e;
 for(int i=0;i<sizeof(e);i++)p[i]=c->busRead8(c,fx_base+i);return e;
}
static Item gear(unsigned kind,unsigned pos,const char*suffix,int hidden){
 Item it=item_create(kind,1);it.pos=pos;
 if(suffix){unsigned n;for(n=0;n<ITEM_SUFFIX_COUNT;n++)if(!strcmp(item_suffixes[n].name,suffix))break;
 assert(n<ITEM_SUFFIX_COUNT);it.enchant=((n+1)<<7)|(hidden?0:0x8000);}
 assert(item_valid(&it));return it;
}
static void cursor(int x,int y){writev("bagX",x);writev("bagY",y);}
static void use(int x,int y){cursor(x,y);key(256);assert(readv("inventoryConfirm")==2);key(1);}
static void open_gear_fixture(int argc,char**argv){
 assert(argc==3);
 setbuf(stdout,NULL);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));
 mCoreConfigInit(&c->config,"phase2-gear");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);
 key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 inv=sym(S,"townInventory");fx_base=sym(S,"townEffects");beltBase=sym(S,"belt");
 key(8);key(16);assert(readv("quickPage")==2);
}
#ifndef GEAR_HELPERS_ONLY
static void drop(int x,int y){cursor(x,y);key(512);assert(readv("inventoryConfirm")==1);key(1);}
static void grab(int x,int y){cursor(x,y);key(1);assert((int)readv("inventoryHeld")>=0);}
static void put(int x,int y){cursor(x,y);key(1);assert((int)readv("inventoryHeld")==-1);}
static void cancel(void){key(2);assert((int)readv("inventoryHeld")==-1);}
static void clear_slot(int n){set_item(n,(Item){.kind=ITEM_EMPTY});}
static void check_mask(unsigned mask){ItemEffects e=effects();if(e.usable!=mask)printf("mask %u expected %u\n",e.usable,mask);assert(e.usable==mask);}
static void run_tests(void){
 assert(readv("hwLightDistance")==1280);
 check_mask(16);assert(effects().weapon_low==2&&effects().weapon_high==6);
 grab(4,4);cursor(4,3);key(1);assert(readv("inventoryHeld")==0&&get_item(0).pos==44);check_mask(16);
 cursor(0,5);key(1);assert(readv("inventoryHeld")==0&&get_item(0).pos==44);check_mask(16);
 put(4,0);check_mask(0);assert(effects().weapon_low==1&&effects().weapon_high==1);
 grab(4,0);put(4,4);check_mask(16);
 use(4,4);check_mask(0);assert(get_item(0).pos==0);use(0,0);check_mask(16);
 puts("PASS gear -> invalid bag/belt rollback, successful drag/drop and quick equip/unequip");
 grab(0,5);put(1,5);assert(c->busRead8(c,beltBase)==ITEM_MANA&&c->busRead8(c,beltBase+1)==ITEM_HEAL);check_mask(16);
 grab(1,5);put(1,0);assert(!c->busRead8(c,beltBase+1));assert(get_item(1).kind==ITEM_HEAL&&get_item(1).pos==1);check_mask(16);
 grab(0,5);cursor(1,0);key(1);assert(readv("inventoryHeld")==ITEM_SLOTS);assert(c->busRead8(c,beltBase)==ITEM_MANA&&get_item(1).kind==ITEM_HEAL);check_mask(16);cancel();
 grab(1,0);cursor(1,4);key(1);assert(readv("inventoryHeld")==1&&get_item(1).kind==ITEM_HEAL);check_mask(16);
 put(0,5);assert(get_item(1).kind==ITEM_MANA&&get_item(1).pos==1&&c->busRead8(c,beltBase)==ITEM_HEAL);check_mask(16);
 grab(1,0);put(1,5);assert(get_item(1).kind==ITEM_EMPTY);check_mask(16);
 drop(1,5);assert(!c->busRead8(c,beltBase+1));check_mask(16);
 puts("PASS belt swaps, belt -> occupied grid rollback, no potion consumed while dragging, belt drop");
 set_item(1,gear(ITEM_RING_5,1,"might",0));set_item(2,gear(ITEM_FULL_HELM,3,0,0));
 use(3,0);check_mask(16);assert(get_item(2).pos==3);
 use(1,0);check_mask(18);assert(effects().stats[0]>=36);use(3,0);check_mask(19);
 grab(1,4);put(1,0);check_mask(16);assert(effects().stats[0]==30&&get_item(2).pos==40);
 use(1,0);check_mask(19);drop(1,4);check_mask(16);assert(effects().stats[0]==30&&get_item(1).kind==ITEM_EMPTY);
 use(0,4);check_mask(16);clear_slot(2);
 puts("PASS unmet requirements, ring enabling helm, automatic invalidation on drag and equipped drop");
 set_item(1,gear(ITEM_RING_5,1,"brilliance",1));use(1,0);check_mask(18);assert(readv("magicStat")==10);
 set_item(2,gear(ITEM_SCROLL_IDENTIFY,3,0,0));use(3,0);assert(get_item(2).kind==ITEM_EMPTY&&readv("magicStat")>10&&effects().max_mana>10);
 writev("magicMana",effects().max_mana*64);drop(1,4);check_mask(16);assert(readv("magicStat")==10&&readv("magicMana")==640);
 set_item(1,gear(ITEM_RING_5,1,"the wolf",0));use(1,0);assert(effects().max_hp>=100);writev("playerHealth",effects().max_hp);
 grab(1,4);put(1,0);check_mask(16);assert(readv("playerHealth")==70);clear_slot(1);
 puts("PASS equipped identification re-evaluates magic, HP/MP clamped on drag/drop");
 unsigned hw=sym(S,"hwLevel");unsigned normal=c->busRead8(c,hw+100);
 unsigned char original[400];
 for(unsigned i=0;i<400;i++)original[i]=c->busRead8(c,hw+i);
 set_item(1,gear(ITEM_RING_5,1,"radiance",0));use(1,0);assert(readv("hwLightDistance")==1792&&c->busRead8(c,hw+100)<normal);
 use(1,4);assert(readv("hwLightDistance")==1280&&c->busRead8(c,hw+100)==normal);clear_slot(1);
 set_item(1,gear(ITEM_RING_5,1,"the dark",0));use(1,0);assert(readv("hwLightDistance")==768&&c->busRead8(c,hw+100)>normal);
 use(1,4);assert(readv("hwLightDistance")==1280&&c->busRead8(c,hw+100)==normal);clear_slot(1);
 for(unsigned i=0;i<400;i++)assert(c->busRead8(c,hw+i)==original[i]);
 puts("PASS light affixes update falloff radius 1280 -> 1792 -> 1280 -> 768 -> 1280 and restore quarter-shade lookup");
 set_item(1,gear(ITEM_RING_5,1,"harmony",0));use(1,0);assert((effects().combat_flags&48)==48);
 set_item(2,gear(ITEM_BUCKLER,2,"blocking",0));use(2,0);assert((effects().combat_flags&112)==112);assert(readv("shieldEquipped")==1);
 drop(5,4);assert((effects().combat_flags&112)==48&&readv("shieldEquipped")==0);
 drop(1,4);assert(!(effects().combat_flags&112));
 puts("PASS highest recovery tier and fast-block flags, no stale shield after drop");
 drop(4,4);check_mask(0);assert(get_item(0).kind==ITEM_EMPTY&&effects().weapon_low==1&&effects().weapon_high==1);
 puts("PASS equipped weapon drop immediately restores unarmed effects");
}
int main(int argc,char**argv){
 open_gear_fixture(argc,argv);
 run_tests();c->deinit(c);
}
#endif
