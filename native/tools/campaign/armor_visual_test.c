/* mGBA equipment appearance fixture. Seed inventory and stats in RAM,
 * then exercise the normal equipment menu. Arguments: ROM, symbols, output folder. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <stddef.h>
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;
#include "../../magic_defs.h"

enum { A=1,B=2,SELECT=4,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128,R=256,L=512 };
static unsigned slots,books,items,effects;
static const char *screens;
static unsigned byteAt(unsigned a){return c->busRead8(c,a);}
static void start(const char*rom,unsigned cls){
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-spells");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));
 c->reset(c);rendered(2);key(START);key(A);key(A);
 for(unsigned i=0;i<cls;i++)key(DOWN);
 key(A);key(A);assert(readv("inTown")&&readv("playerClass")==cls);
 assert(byteAt(slots)==FRENZY_SLOT+cls&&readv("magicSelected")==FRENZY_SLOT+cls);
 assert(byteAt(slots+1)==255&&byteAt(slots+2)==255&&byteAt(slots+3)==255);
}
static void dungeon(void){
 int x=readv("dungeonDownX")*256+128,z=readv("dungeonDownZ")*256+128;
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);key(A);assert(!readv("inTown"));empty();rendered(4);
}
static void use(int staff){
 if(!readv("quickPage")){key(START);key(RIGHT);}
 assert(readv("quickPage")==2);
 if(staff){for(int i=0;i<4;i++)key(DOWN);for(int i=0;i<4;i++)key(RIGHT);}
 key(R);key(A);
}
static void leave(void){if(readv("quickPage")||readv("magicMenu"))key(START);}

int main(int argc,char**argv){
 assert(argc==4);setbuf(stdout,NULL);S=argv[2];screens=argv[3];mLogSetDefaultLogger(&logger);
 slots=sym(S,"quickSlots");books=sym(S,"townBookLevels");items=sym(S,"townInventory");effects=sym(S,"townEffects");
 int kinds[]={ITEM_LEATHER,ITEM_CHAIN_MAIL,ITEM_FULL_PLATE_MAIL};
 for(int cl=0;cl<3;cl++){
 start(argv[1],cl);
 writev("px",2832);writev("pz",16980);writev("fx",2832*256);writev("fz",16980*256);writev("yaw",76);writev("heading",76);writev("floorCached",0);rendered(5);
 c->busWrite8(c,sym(S,"campaignHeroes")+20*cl+8,180);
 for(int j=0;j<3;j++){
 c->busWrite16(c,effects,180);
 for(int i=0;i<47;i++)c->busWrite8(c,items+i*sizeof(Item)+offsetof(Item,kind),ITEM_EMPTY);
 Item it={.seed=1234,.kind=kinds[j],.durability=20,.pos=0};
 for(size_t i=0;i<sizeof it;i++)c->busWrite8(c,items+sizeof it+i,((unsigned char*)&it)[i]);
 use(0);leave();rendered(5);
 int pos=byteAt(items+sizeof it+offsetof(Item,pos)),usable=byteAt(effects+offsetof(ItemEffects,usable));
 printf("class%d armor%d pos%d usable%d AC%d\n",cl,j,pos,usable,c->busRead16(c,effects+offsetof(ItemEffects,armor)));
 assert(pos==40+EQUIP_CHEST&&(usable&(1<<EQUIP_CHEST)));
 assert(byteAt(sym(S,"armorTier"))==j);
 for(int d=0;d<8;d++){
  writev("heading",(76+32*d)&255);rendered(6);run(2);
  screenshot(200+100*d+10*cl+j,screens);
 }
 for(int m=0;m<3;m++){
  writev("heading",204);writev("magicCastClass",cl);writev("magicCastId",m+1);writev("magicCasting",1);
  writev("attackTime",(cl==0?7:cl==1?5:4)*820);rendered(5);run(2);
  screenshot(1000+m*100+10*cl+j,screens);
  writev("magicCasting",0);writev("attackTime",0);
 }
 key(START);key(RIGHT);
 for(int k=0;k<4;k++)key(DOWN);
 for(int k=0;k<6;k++)key(RIGHT);
 key(A);for(int k=0;k<4;k++)key(UP);for(int k=0;k<6;k++)key(LEFT);key(A);leave();rendered(4);
 assert(byteAt(items+sizeof it+offsetof(Item,pos))==0);
 assert(!byteAt(sym(S,"armorTier"))&&!readv("campaignInflateFailures"));
 printf("PASS equip, 8 headings, 3 casts and unequip class%d tier%d\n",cl,j);
 }c->deinit(c);}
}
