/* Link with campaign/port_items/{core,shop}.c and mGBA.
 * Pin a real level-one map, then vary only the loot streams during A presses.
 * The enemy fixture lowers HP to isolate die() and the post-kill pickup. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
#include "../../campaign/port_items/src/spells.h"

enum { GOLD=1, MANA_POTION=3, FIRST_NATIVE=8, CHEST=1, COFFIN=2, BARREL=3, CRATE=6 };
static unsigned drops,pool,inventory,props;
static const unsigned mapSeed=0x2968255fu;
static void readBytes(unsigned addr,void *data,unsigned size){
 for(unsigned i=0;i<size;i++)((unsigned char*)data)[i]=c->busRead8(c,addr+i);
}
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);
 writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static void checkDrop(unsigned kind,unsigned amount,const Item*expected){
 assert(readv("dungeonDropCount")==1);
 assert(c->busRead8(c,drops+8+6)==kind&&c->busRead16(c,drops+8+4)==amount);
 if(expected){
  Item actual;readBytes(pool+(kind-FIRST_NATIVE)*sizeof(Item),&actual,sizeof actual);
  assert(item_valid(&actual)&&!memcmp(&actual,expected,sizeof actual));
 }
}
static void take(unsigned kind,unsigned amount,const Item *expected){
 unsigned gold=readv("purse");
 position(c->busRead16(c,drops+8),c->busRead16(c,drops+8+2));key(1);
 assert(readv("dungeonDropCount")==0);
 if(kind==GOLD){assert(readv("purse")==gold+amount);return;}
 if(kind==MANA_POTION){assert(c->busRead8(c,sym(S,"belt")+2)==ITEM_MANA);return;}
 assert(expected);
 char name[64],shown[64];item_name(expected,name);readBytes(readv("pickupNotice"),shown,sizeof shown);
 assert(!strncmp(name,shown,sizeof shown));
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  Item actual;readBytes(inventory+i*sizeof(Item),&actual,sizeof actual);actual.pos=expected->pos;
  if(!memcmp(expected,&actual,sizeof actual))return;
 }
 assert(!"missing native pickup");
}
static void openContainer(unsigned i,unsigned prop,unsigned seed,unsigned kind,unsigned amount,const Item *expected){
 assert(i<readv("worldPropCount")&&c->busRead8(c,props+i*8+4)==prop);
 int x=c->busRead16(c,props+i*8),z=c->busRead16(c,props+i*8+2);
 writev("dungeonSeed",seed);writev("campaignSeed",seed);position(x,z-175);
 if(prop==CHEST){
  /* Leave exactly one ground slot for a quest reward. */
  for(unsigned j=1;j<15;j++){
   c->busWrite16(c,drops+j*8,32);c->busWrite16(c,drops+j*8+2,32);c->busWrite8(c,drops+j*8+6,GOLD);
  }
  writev("dungeonDropCount",14);key(1);
  assert(!(readv("spentProps")&(1u<<i))&&readv("dungeonDropCount")==14);
  for(unsigned j=1;j<15;j++)c->busWrite8(c,drops+j*8+6,0);
  writev("dungeonDropCount",0);
  puts("PASS chest remains unopened with only the quest slot free");
 }
 key(1);writev("dungeonSeed",mapSeed);writev("campaignSeed",mapSeed);
 assert(readv("spentProps")&(1u<<i));checkDrop(kind,amount,expected);
 assert(c->busRead16(c,drops+8)!=x||c->busRead16(c,drops+10)!=z);
 if(prop==CHEST){
  writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
  c->busWrite8(c,pool+4,ITEM_EMPTY);writev("dungeonDropCount",0);
  writev("quickPage",8);writev("confirmAction",3);key(1);run(100);
  checkDrop(kind,amount,expected);assert(readv("spentProps")&(1u<<i));
  puts("PASS exact native drop and spent state survive Flash reload");
 }
 take(kind,amount,expected);
}
static void killAndPickUp(void){
 unsigned e=sym(S,"enemies");
 int x=c->busRead16(c,props+14*8),z=c->busRead16(c,props+14*8+2);
 for(unsigned j=0;j<40;j++)c->busWrite8(c,e+j,0);
 c->busWrite32(c,e,x);c->busWrite32(c,e+4,z);c->busWrite16(c,e+24,1);
 c->busWrite16(c,e+26,64);c->busWrite8(c,e+28,6);c->busWrite8(c,e+33,255);
 writev("campaignSeed",0x994ad5cau);
 position(x+220,z);writev("heading",192);c->setKeys(c,0);run(20);c->setKeys(c,1);
 for(unsigned t=0;t<2000&&c->busRead16(c,e+24);t++)c->runFrame(c);
 c->setKeys(c,0);rendered(2);writev("campaignSeed",mapSeed);assert(!c->busRead16(c,e+24));
 Item cap=item_create_level(ITEM_CAP,0xd003ac66u,1);
 checkDrop(FIRST_NATIVE,1,&cap);take(FIRST_NATIVE,1,&cap);
 puts("PASS melee kill generates a native cap and preserves it on pickup");
}
int main(int argc,char**argv){
 assert(argc==3||argc==4);S=argv[2];mLogSetDefaultLogger(&logger);
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-loot");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));
 c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 writev("dungeonSeed",mapSeed);writev("campaignSeed",mapSeed);
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);
 assert(!readv("inTown")&&readv("dungeonFloorNumber")==0);empty();
 drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");
 inventory=sym(S,"townInventory");props=sym(S,"worldProps");
 portItemDepth=1;
 Item staff=item_create_level(ITEM_STAFF,0x3b7c440fu,2);item_generate_magic(&staff,2,0);
 assert(staff.enchant==0x2c00);
 openContainer(4,CHEST,0xad83bce6u,FIRST_NATIVE,1,&staff);
 Item book=item_create_level(ITEM_BOOK_FIRE,0x70eb594cu,2);
 assert(!item_scroll(&book)&&item_spell(&book)==SPELL_CHARGED);
 openContainer(5,COFFIN,0x5284182bu,FIRST_NATIVE,1,&book);
 openContainer(6,BARREL,0xb88baa7du,MANA_POTION,1,NULL);
 openContainer(14,CRATE,0xf9f63447u,GOLD,9,NULL);
 puts("PASS enchanted staff, Charged Bolt book, belt mana potion and nine gold from four container types");
 killAndPickUp();assert(!readv("campaignInflateFailures"));c->deinit(c);
}
