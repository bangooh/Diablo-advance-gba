/* ROM, corresponding nm symbol file, output directory. Fixtures select the
 * quest roll and travel request, reposition the player, isolate the quest
 * actor and inject full ground. Interactions, hand-ins and saves use keys. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;typedef uint16_t u16;
#include "../../campaign/monster_roster.h"
enum { BOOK=24, ARMOR=25, WEAPON=26, LATE_SLOT=78 };
static unsigned quests,actors,actor,props,drops,pool,bag;
static unsigned byte(unsigned addr){return c->busRead8(c,addr);}
static unsigned half(unsigned addr){return c->busRead16(c,addr);}
static unsigned word(unsigned addr){return c->busRead32(c,addr);}
static unsigned status(unsigned id){return byte(quests+id);}
static unsigned stage(unsigned id){return byte(quests+16+id);}
static unsigned roll(unsigned s){
 s^=s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;return s^(s>>16);
}
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);
 writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);
 writev("heading",0);writev("yaw",0);
}
static void quietOthers(void){
 for(int i=0;i<80;i++)if(i!=LATE_SLOT)c->busWrite16(c,actors+40*i+24,0);
}
static void start(const char*rom,int war,int legacy){
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"quest-late");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));
 c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 quests=sym(S,"campaignQuests");actors=sym(S,"enemies");actor=actors+LATE_SLOT*40;
 props=sym(S,"worldProps");drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");bag=sym(S,"townInventory");
 c->busWrite8(c,quests+11,war);c->busWrite8(c,quests+4,!war);
 unsigned version=sym(S,"questWorldVersion");
 assert(byte(version)==3);if(legacy)c->busWrite8(c,version,0);
 c->busWrite8(c,sym(S,"campaignRegionRequest"),war?13:14);key(1);
 assert(!readv("inTown")&&readv("dungeonFloorNumber")== (war?12:13));
}
static unsigned carried(unsigned kind){
 unsigned n=0;for(unsigned i=0;i<ITEM_SLOTS;i++)n+=byte(bag+16*i+4)==kind;return n;
}
static unsigned findItem(unsigned kind,unsigned seed){
 unsigned found=0;
 for(unsigned i=1;i<16;i++){
  unsigned d=drops+i*8,id=byte(d+6);if(id<8)continue;
  unsigned item=pool+(id-8)*16;
  if((kind==ITEM_EMPTY||byte(item+4)==kind)&&(!seed||word(item)==seed)){assert(!found);found=d;}
 }
 return found;
}
static unsigned getItem(unsigned d){assert(d&&byte(d+6)>=8);return pool+(byte(d+6)-8)*16;}
static void pickup(unsigned kind){
 unsigned d=findItem(kind,0);assert(d);position(half(d),half(d+2));key(1);
 assert(carried(kind)==1&&!findItem(kind,0));
}
static void fillGround(void){
 for(unsigned i=1;i<16;i++){
  unsigned d=drops+i*8;assert(!byte(d+6));
  c->busWrite16(c,d,readv("dungeonSpawnX"));c->busWrite16(c,d+2,readv("dungeonSpawnZ"));
  c->busWrite16(c,d+4,1);c->busWrite8(c,d+6,1);
 }
 writev("dungeonDropCount",15);
}
static void freeGround(unsigned n){
 for(unsigned i=1;i<=n;i++){
  unsigned d=drops+i*8;assert(byte(d+6)==1);
  c->busWrite8(c,d+6,0);
 }
 writev("dungeonDropCount",15-n);
}
static void reload(unsigned q){
 unsigned level=readv("dungeonFloorNumber"),state=status(q),s=stage(q),map=mapHash();
 writev("playerHealth",70);writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 c->busWrite8(c,quests+q,0);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);
 assert(readv("dungeonFloorNumber")==level&&mapHash()==map&&status(q)==state&&stage(q)==s);
}
static int propIndex(int kind){
 for(int i=0;i<(int)readv("worldPropCount");i++)if(byte(props+i*8+4)==kind)return i;
 return -1;
}
static void approachProp(int i){
 assert(i>=0);unsigned p=props+8*i;position(half(p),half(p+2)-170);
}
static void approachActor(void){position(word(actor),word(actor+4)-190);}
static void warlord(const char*rom,const char*dir,int legacy){
 start(rom,1,legacy);
 unsigned origin=half(sym(S,"campaignWarlordOrigin")),closed=mapHash(),seed=readv("campaignSeed");
 assert(byte(actor+28)==CAMPAIGN_MONSTER_WARLORD_OF_BLOOD&&half(actor+24)>0);
 if(!legacy){
  assert(origin&&origin+7*80+6==(word(actor)>>8)+80*(word(actor+4)>>8));
  static const unsigned short guard[]={162,166,170,171,333,733,802,806,810,811};
  for(unsigned i=0;i<10;i++){
   unsigned e=actors+i*40;
   assert(byte(e+28)==CAMPAIGN_MONSTER_STEEL_LORD&&half(e+24));
   assert((word(e)>>8)+80*(word(e+4)>>8)==origin+guard[i]);
  }
  puts("PASS F13 Warlord and 10 Steel Lords at native DUN coordinates");
 }
 quietOthers();int book=propIndex(BOOK);assert(book>=0);
 assert(status(11)==1&&!stage(11));approachActor();unsigned hp=half(actor+24);
 c->setKeys(c,1);run(130);c->setKeys(c,0);rendered(3);
 assert(!stage(11)&&half(actor+24)==hp&&readv("dungeonFloorNumber")==12);
 approachProp(book);key(1);
 assert(status(11)==2&&stage(11)==1&&(readv("spentProps")&(1u<<book)));
 assert((closed==mapHash())==legacy);
 if(legacy){
  puts("PASS pre-quest save fallback retains its old terrain while activating the book");
  c->deinit(c);return;
 }
 c->busWrite8(c,actor+33,255);approachActor();rendered(6);assert(stage(11)==2);
 position(word(actor)+410,word(actor+4)-240);rendered(3);screenshot(131,dir);
 approachActor();puts("PASS F13 sealed boss, book opens native room, sight starts combat");
 fillGround();c->busWrite16(c,actor+24,1);
 c->setKeys(c,1);for(int i=0;i<1800&&half(actor+24);i++){writev("playerHealth",70);c->runFrame(c);}
 c->setKeys(c,0);rendered(4);assert(!half(actor+24)&&status(11)==3&&stage(11)==131);
 for(int i=1;i<16;i++)assert(byte(drops+8*i+6)==1);
 reload(11);assert(!half(actor+24)&&stage(11)==131);
 freeGround(15);rendered(20);assert(stage(11)==3&&findItem(ITEM_EMPTY,roll(seed^0x52574400u^11)));
 puts("PASS Warlord reward survives full ground and Flash reload without overwriting items");
 unsigned armor=0,weapons=0,opened=mapHash();
 for(unsigned i=0;i<readv("worldPropCount");i++){
  unsigned p=props+i*8,k=byte(p+4);
  if(k!=ARMOR&&k!=WEAPON)continue;
  if(k==ARMOR)armor++;else weapons++;
  unsigned cell=(half(p)>>8)+80*(half(p+2)>>8);
  unsigned rackSeed=roll(seed^0x57415252u^(cell*0x4751u));
  for(unsigned a=0;a<4&&!(readv("spentProps")&(1u<<i));a++){
   position(half(p)+(a==2?-150:a==3?150:0),half(p+2)+(a==0?-150:a==1?150:0));key(1);
  }
  assert(readv("spentProps")&(1u<<i));
  unsigned item=getItem(findItem(ITEM_EMPTY,rackSeed)),kind=byte(item+4);
  if(k==ARMOR)assert(kind==ITEM_BREAST_PLATE||(kind>=ITEM_PLATE_MAIL&&kind<=ITEM_FULL_PLATE_MAIL));
  else assert((kind>=ITEM_SHORT_SWORD&&kind<=ITEM_LONG_BOW)||(kind>=ITEM_DAGGER&&kind<=ITEM_LONG_WAR_BOW));
 }
 assert(armor==2&&weapons==4&&readv("dungeonDropCount")==7);
 unsigned spent=readv("spentProps");reload(11);
 assert(mapHash()==opened&&readv("spentProps")==spent&&readv("dungeonDropCount")==7&&!half(actor+24));
 puts("PASS two armor stands and four weapon racks yield stable seeded gear once, room persists");
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
static void lachdanan(const char*rom,const char*dir){
 start(rom,0,0);quietOthers();
 unsigned seed=readv("campaignSeed");
 assert(byte(actor+28)==CAMPAIGN_MONSTER_LACHDANAN&&half(actor+24));
 position(word(actor)+230,word(actor+4)-260);rendered(5);screenshot(141,dir);
 approachActor();key(1);
 assert(status(4)==2&&stage(4)==1&&half(actor+24));key(1);assert(stage(4)==1&&half(actor+24));
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);
 assert(readv("dungeonFloorNumber")==14&&stage(4)==2);empty();
 assert(findItem(ITEM_GOLDEN_ELIXIR,roll(seed^0x454c4958u)));
 reload(4);pickup(ITEM_GOLDEN_ELIXIR);
 position(readv("dungeonSpawnX"),readv("dungeonSpawnZ"));key(1);
 assert(readv("dungeonFloorNumber")==13&&byte(actor+28)==CAMPAIGN_MONSTER_LACHDANAN&&half(actor+24));
 quietOthers();approachActor();fillGround();key(1);
 assert(stage(4)==2&&half(actor+24)&&carried(ITEM_GOLDEN_ELIXIR)==1);
 puts("PASS neutral Lachdanan, F15 Golden Elixir, return and blocked hand-in preserves item");
 freeGround(1);key(1);
 assert(!carried(ITEM_GOLDEN_ELIXIR)&&status(4)==3&&stage(4)==131&&!half(actor+24));
 unsigned veil=findItem(ITEM_VEIL_OF_STEEL,roll(seed^0x5645494cu));assert(veil);
 assert(half(getItem(veil)+10)==0x4007);
 reload(4);assert(stage(4)==131&&!half(actor+24));
 pickup(ITEM_VEIL_OF_STEEL);rendered(24);
 assert(stage(4)==3&&findItem(ITEM_EMPTY,roll(seed^0x52574400u^4)));
 reload(4);assert(!half(actor+24)&&carried(ITEM_VEIL_OF_STEEL)==1&&!findItem(ITEM_VEIL_OF_STEEL,0));
 assert(findItem(ITEM_EMPTY,roll(seed^0x52574400u^4)));
 puts("PASS Veil of Steel and separate deferred reward persist exactly once across Flash reloads");
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
int main(int argc,char**argv){
 assert(argc==4);setbuf(stdout,NULL);S=argv[2];mLogSetDefaultLogger(&logger);
 warlord(argv[1],argv[3],0);lachdanan(argv[1],argv[3]);warlord(argv[1],argv[3],1);
}
