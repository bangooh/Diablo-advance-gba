/* mGBA quest test. Arguments: ROM, symbol table, screenshot directory [seed].
 * Position the hero, isolate the live quest actor and constrain drop capacity.
 * All conversations, item pickups, prop interactions and kills go through A. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <stddef.h>
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;typedef uint16_t u16;
#include "../../campaign/monster_roster.h"
enum { SPEAKER=78, SHELF=27, DROP_SIZE=8, ENEMY_SIZE=40 };
static unsigned quests,actor,drops,pool,props,seed;
static const char*screens;
static unsigned b(unsigned a){return c->busRead8(c,a);}
static unsigned h(unsigned a){return c->busRead16(c,a);}
static unsigned w(unsigned a){return c->busRead32(c,a);}
static unsigned qstate(unsigned q){return b(quests+q);}
static unsigned stage(unsigned q){return b(quests+16+q);}
static unsigned hashSeed(unsigned s){s^=s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;return s^(s>>16);}
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("yaw",0);writev("heading",0);writev("floorCached",0);writev("quickPage",0);
 writev("aNeedsRelease",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static void approach(void){position(w(actor),w(actor+4)-226);rendered(3);}
static void leaveSight(void){
 unsigned cells=readv("dungeonCells");
 for(unsigned cell=81;cell<6319;cell++){
  int x=(cell%80)*256+128,z=(cell/80)*256+128;
  if(b(cells+cell)==1&&(abs(x-(int)w(actor))>4096||abs(z-(int)w(actor+4))>4096)){
   position(x,z);run(40);return;
  }
 }
 assert(0);
}
static void isolate(unsigned type){
 assert(h(actor+24)>0&&b(actor+28)==type);
 unsigned enemies=sym(S,"enemies");
 for(unsigned i=0;i<80;i++)if(i!=SPEAKER)c->busWrite16(c,enemies+i*ENEMY_SIZE+24,0);
 printf("speaker %u floor %u at %u,%u hp%u\n",type,readv("dungeonFloorNumber")+1,w(actor),w(actor+4),h(actor+24));
}
static void fillGround(int full){
 for(unsigned i=1;i<16;i++){
  unsigned d=drops+i*DROP_SIZE;
  c->busWrite16(c,d,readv("dungeonSpawnX"));c->busWrite16(c,d+2,readv("dungeonSpawnZ"));
  c->busWrite16(c,d+4,1);c->busWrite8(c,d+6,full?1:0);
 }
 writev("dungeonDropCount",full?15:0);
}
static unsigned firstItem(unsigned expect){
 unsigned found=0,a=0;
 for(unsigned i=1;i<16;i++){
  unsigned d=drops+i*DROP_SIZE;
  if(b(d+6)>=8){assert(b(d+6)<72);found++;a=d;}
 }
 assert(found==expect);return a;
}
static unsigned dropItem(unsigned d){return pool+sizeof(Item)*(b(d+6)-8);}
static void checkBook(unsigned d){
 unsigned it=dropItem(d),flags=b(it+offsetof(Item,flags));
 assert(b(it+offsetof(Item,kind))==ITEM_BOOK_FIRE&&flags>0&&flags<=36);
}
static void collect(unsigned d){
 position(h(d),h(d+2));key(1);assert(!b(d+6));firstItem(0);
}
static void save(void){
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);key(8);
}
static void load(unsigned q,unsigned expected){
 c->busWrite8(c,quests+16+q,55);
 writev("quickPage",8);writev("confirmAction",3);key(1);run(120);
 assert(stage(q)==expected);
}
static void combat(unsigned q,int defer){
 unsigned done=q==2?8:4;
 assert(qstate(q)==2&&stage(q)==done-1&&h(actor+24)>0);
 fillGround(defer);approach();
 /* Preserve native hit, damage, death and loot logic with a one-hit enemy. */
 c->busWrite16(c,actor+24,1);c->busWrite8(c,actor+33,255);
 c->busWrite16(c,sym(S,"townEffects")+offsetof(ItemEffects,to_hit),255);
 c->setKeys(c,1);for(unsigned f=0;f<1200&&h(actor+24);f++)c->runFrame(c);
 c->setKeys(c,0);run(100);
 assert(!h(actor+24)&&qstate(q)==3);
 if(defer){
  assert(stage(q)==(128|done));firstItem(0);
  for(unsigned i=1;i<16;i++)assert(b(drops+i*8+6)==1);
  save();load(q,128|done);assert(!h(actor+24));
  c->busWrite8(c,drops+8+6,0);writev("dungeonDropCount",14);run(100);
  puts("PASS deferred award survives Flash and keeps all occupied ground slots intact");
 }
 assert(stage(q)==done);
 unsigned d=firstItem(1),it=dropItem(d),kind=b(it+offsetof(Item,kind));
 assert(w(it)==hashSeed(seed^0x52574400u^q));
 if(q==2)assert(kind==ITEM_CLUB||kind==ITEM_MACE||kind==ITEM_MORNING_STAR||
                 kind==ITEM_WAR_HAMMER||kind==ITEM_SPIKED_CLUB||kind==ITEM_FLAIL||kind==ITEM_MAUL);
 save();load(q,done);assert(!h(actor+24)&&firstItem(1)==d);
 collect(d);run(100);firstItem(0);assert(stage(q)==done);
 printf("PASS q%u hostile actor defeated through melee, one reward kind %u, no reissue after Flash or pickup\n",q,kind);
}
static void gharbad(void){
 isolate(CAMPAIGN_MONSTER_GHARBAD_THE_WEAK);assert(qstate(2)==1&&!stage(2));
 fillGround(0);approach();unsigned health=h(actor+24);key(1);
 assert(qstate(2)==2&&stage(2)==1);screenshot(80,screens);
 key(1);assert(stage(2)==1&&h(actor+24)==health);firstItem(0);
 leaveSight();assert(stage(2)==2);approach();fillGround(1);key(1);assert(stage(2)==2);
 fillGround(0);key(1);assert(stage(2)==3);
 unsigned d=firstItem(1);assert(w(dropItem(d))==hashSeed(seed^0x71756573u^2^(2*0x34343u)));
 screenshot(81,screens);save();load(2,3);assert(firstItem(1)==d);collect(d);
 approach();key(1);assert(stage(2)==3);firstItem(0);
 leaveSight();assert(stage(2)==4);approach();key(1);assert(stage(2)==5);key(1);assert(stage(2)==5);
 leaveSight();assert(stage(2)==6);approach();key(1);
 puts("PASS Gharbad three leave-sight gates, gift retry, pickup and no duplicate on repeat talks");
 combat(2,1);
}
static unsigned shelf(void){
 for(unsigned i=0;i<readv("worldPropCount");i++)if(b(props+8*i+4)==SHELF)return i;
 assert(0);return 0;
}
static void zhar(void){
 isolate(CAMPAIGN_MONSTER_ZHAR_THE_MAD);assert(qstate(3)==1&&!stage(3));
 fillGround(0);approach();unsigned i=shelf(),p=props+i*8;
 assert(!(readv("spentProps")&(1u<<i)));save();
 fillGround(1);key(1);assert(!stage(3)&&qstate(3)==1);fillGround(0);key(1);
 assert(stage(3)==1&&qstate(3)==2);
 unsigned d=firstItem(1);checkBook(d);screenshot(82,screens);collect(d);approach();key(1);
 assert(stage(3)==1);firstItem(0);leaveSight();assert(stage(3)==2);approach();key(1);assert(stage(3)==3);
 puts("PASS Zhar grants exactly one book, leaves neutral state after player leaves sight and talks again");
 /* Reload the pre-talk state for the alternate bookcase route. */
 load(3,0);assert(qstate(3)==1&&shelf()==i&&h(actor+24));
 /* Stand on the approach side, outside the shelf collision radius. */
 int sx=h(p),sz=h(p+2),dx=(int)w(actor)-sx,dz=(int)w(actor+4)-sz;
 int x=sx+104*((dx>0)-(dx<0)),z=sz+104*((dz>0)-(dz<0));
 /* Simulate an unseen mage and check that the shelf remains usable. */
 leaveSight();c->busWrite32(c,actor,readv("px"));c->busWrite32(c,actor+4,readv("pz"));
 position(x,z);key(1);
 assert((readv("spentProps")&(1u<<i))&&qstate(3)==1&&!stage(3));checkBook(firstItem(1));
 puts("PASS unseen Zhar stays neutral while his shelf still grants a book");
 load(3,0);assert(qstate(3)==1&&shelf()==i&&h(actor+24));
 position(x,z);fillGround(1);key(1);
 assert(!(readv("spentProps")&(1u<<i))&&!stage(3));fillGround(0);
 key(1);assert((readv("spentProps")&(1u<<i))&&qstate(3)==2&&stage(3)==3);
 d=firstItem(1);checkBook(d);screenshot(83,screens);
 puts("PASS operating Zhar's shelf while visible grants one book and provokes him, with full-ground rollback");
 combat(3,0);assert(shelf()==i&&(readv("spentProps")&(1u<<i)));
}
int main(int argc,char**argv){
 assert(argc==4||argc==5);S=argv[2];screens=argv[3];seed=argc==5?(unsigned)strtoul(argv[4],0,0):0x2968255fu;
 setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));
 mCoreConfigInit(&c->config,"completion-talkers");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int n=0;n<4;n++)key(1);
 quests=sym(S,"campaignQuests");actor=sym(S,"enemies")+SPEAKER*ENEMY_SIZE;
 drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");props=sym(S,"worldProps");
 writev("campaignSeed",seed);writev("dungeonSeed",seed);
 for(unsigned q=0;q<16;q++){c->busWrite8(c,quests+q,1);c->busWrite8(c,quests+16+q,0);}
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);assert(!readv("inTown"));
 for(int floor=2;floor<=8;floor++){
  travel(0);
  if(floor==4){
   gharbad();
   /* The independent sign quest gates these stairs in all-quest fixtures. */
   c->busWrite8(c,quests+7,3);c->busWrite8(c,quests+16+7,3);
  }
  if(floor==8)zhar();
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);return 0;
}
