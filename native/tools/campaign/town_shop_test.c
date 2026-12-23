#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
static void pose(int x,int z){writev("px",x*256+128);writev("pz",z*256+128);writev("fx",(x*256+128)*256);writev("fz",(z*256+128)*256);writev("floorCached",0);writev("aNeedsRelease",0);writev("meleeLock",-1);}
static unsigned inventoryCount(void){unsigned n=0,p=sym(S,"townInventory");for(unsigned i=0;i<47;i++)n+=c->busRead8(c,p+i*16+4)<105;return n;}
static unsigned inventoryHash(void){unsigned h=2166136261u,p=sym(S,"townInventory");for(unsigned i=0;i<47*16;i++)h=(h^c->busRead8(c,p+i))*16777619u;return h;}
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-shop");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 unsigned npcs=sym(S,"townNpcs");
 for(unsigned n=0;n<9;n++){int x=c->busRead16(c,npcs+n*8),z=c->busRead16(c,npcs+n*8+2);pose(x+1,z);key(1);assert(readv("quickPage")==10&&readv("townNpc")==n);rendered(2);screenshot(n,argv[3]);key(2);assert(!readv("quickPage"));}
 pose(55,24);key(1);assert(readv("townNpc")==0);key(1);assert(readv("townMenuMode")==6);screenshot(9,argv[3]);key(1);assert(readv("townMenuMode")==4);key(1);assert(readv("townMenuMode")==6);key(1);assert(readv("townMenuMode")==4);rendered(2);screenshot(10,argv[3]);key(128);key(2);assert(readv("townMenuMode")==6);key(2);assert(!readv("townMenuMode"));
 writev("purse",50000);key(128);key(1);assert(readv("townMenuMode")==1);rendered(2);screenshot(11,argv[3]);key(1);assert(readv("townMenuMode")==2);unsigned price=readv("townQuotePrice"),before=inventoryCount();screenshot(12,argv[3]);key(1);assert(readv("townResult")==1&&readv("purse")==50000-price&&inventoryCount()==before+1);puts("PASS smith buy debits exact quote and adds native item");
 key(2);key(2);key(2);assert(!readv("quickPage"));
 writev("quickPage",2);writev("inventoryHeld",-1);writev("bagX",0);writev("bagY",0);rendered(3);screenshot(13,argv[3]);
 unsigned hash=inventoryHash(),gold=readv("purse"),sold=c->busRead32(c,sym(S,"townStocks")+4);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);unsigned notice=readv("systemNotice");char message[64]={0};for(int i=0;i<63;i++){message[i]=c->busRead8(c,notice+i);if(!message[i])break;}assert(!strcmp(message,"Game saved"));
 writev("purse",1);c->busWrite32(c,sym(S,"townStocks")+4,0);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);assert(inventoryHash()==hash&&readv("purse")==gold&&c->busRead32(c,sym(S,"townStocks")+4)==sold);puts("PASS native item fields, gold and sold stock survive Flash save/load");
 /* Equipment and dropped native record survive a town/dungeon round trip. */
 writev("quickPage",2);writev("bagY",0);writev("bagX",0);key(256);key(1);unsigned inv=sym(S,"townInventory");assert(c->busRead8(c,inv+16+6)==40);
 writev("bagY",4);writev("bagX",0);key(256);key(1);assert(c->busRead8(c,inv+16+6)<40);
 writev("bagY",0);writev("bagX",0);key(512);key(1);assert(inventoryCount()==1);unsigned drop=sym(S,"dungeonDrops"),record=c->busRead8(c,drop+8+6);assert(record>=8);unsigned itemSeed=c->busRead32(c,sym(S,"townDropItems")+(record-8)*16);
 writev("quickPage",0);pose(17,58);key(1);assert(!readv("inTown"));key(1);assert(readv("inTown"));assert(c->busRead8(c,drop+8+6)==record);assert(c->busRead32(c,sym(S,"townDropItems")+(record-8)*16)==itemSeed);
 pose(55,24);key(1);assert(inventoryCount()==2&&!c->busRead8(c,drop+8+6));puts("PASS equip/unequip and exact dropped-item identity across town/dungeon travel and pickup");
 assert(!readv("campaignInflateFailures"));puts("PASS all nine NPC menus, original gossip scroll, purchase confirmation, native inventory graphics");
 /* Ten native belt slots: move, swap, use, drop and flash persistence. */
 unsigned beltAddress=sym(S,"belt");assert(c->busRead8(c,beltAddress)==ITEM_HEAL&&c->busRead8(c,beltAddress+1)==ITEM_MANA);
 writev("quickPage",2);writev("bagY",5);writev("bagX",0);key(1);assert(readv("inventoryHeld")==47);writev("bagY",0);writev("bagX",8);key(1);assert(!c->busRead8(c,beltAddress)&&inventoryCount()==3);
 key(1);writev("bagY",5);writev("bagX",9);key(1);assert(c->busRead8(c,beltAddress+9)==ITEM_HEAL&&inventoryCount()==2);
 key(1);writev("bagX",1);key(1);assert(c->busRead8(c,beltAddress+1)==ITEM_HEAL&&c->busRead8(c,beltAddress+9)==ITEM_MANA);
 writev("playerHealth",1);key(256);key(1);assert(!c->busRead8(c,beltAddress+1)&&readv("playerHealth")>1);
 writev("bagX",9);key(512);key(1);assert(!c->busRead8(c,beltAddress+9));
 for(unsigned i=0;i<10;i++)c->busWrite8(c,beltAddress+i,i<3?ITEM_HEAL+i:ITEM_FULL_HEAL+i-3);writev("bagX",9);rendered(3);screenshot(26,argv[3]);assert(c->busRead16(c,0x50002a0+9*2)==(3|8<<5|31<<10));
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);for(unsigned i=0;i<10;i++)c->busWrite8(c,beltAddress+i,0);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);for(unsigned i=0;i<10;i++)assert(c->busRead8(c,beltAddress+i)==(i<3?ITEM_HEAL+i:ITEM_FULL_HEAL+i-3));
 puts("PASS ten belt slots, backpack transfer, slot swap, use/drop, exact OBJ colors and Flash save/load");
 /* UI fixtures use native catalog constructors, then enter real ROM drawing. */
 Item unique={0};int found=0;for(unsigned id=0;id<ITEM_UNIQUE_COUNT&&!found;id++)for(unsigned kind=1;kind<ITEM_COUNT&&!found;kind++){unique=item_create(kind,123);if(item_make_unique(&unique,id)&&item_power_count(&unique)>=6){unique.enchant|=0x8000;found=1;}}
 assert(found);unique.pos=0;for(unsigned i=0;i<47;i++)c->busWrite8(c,inv+i*16+4,255);for(unsigned i=0;i<sizeof unique;i++)c->busWrite8(c,inv+i,((unsigned char*)&unique)[i]);
 writev("quickPage",2);writev("bagX",0);writev("bagY",0);writev("inventoryHeld",-1);rendered(3);screenshot(14,argv[3]);assert(readv("info_count")>0);
 for(unsigned cls=0;cls<3;cls++){writev("playerClass",cls);rendered(3);screenshot(21+cls,argv[3]);}writev("playerClass",0);
 unsigned quotePrice;assert(shop_service_quote(SHOP_SMITH_SELL,&unique,&quotePrice)==SHOP_OK);writev("quickPage",10);writev("townMenuMode",2);writev("townAction",5);writev("townSlot",0);writev("townQuotePrice",quotePrice);writev("townSpeechRow",0);rendered(3);screenshot(24,argv[3]);for(unsigned i=0;i<10;i++)key(128);assert(readv("townSpeechRow")>0);screenshot(25,argv[3]);
 const unsigned pages[]={1,4,5,6,3,7};for(unsigned i=0;i<sizeof pages/sizeof *pages;i++){writev("quickPage",pages[i]);writev("menuCursor",0);rendered(3);screenshot(15+i,argv[3]);}
 /* Moving from the title's palette to a game menu must publish new colors. */
 writev("quickPage",9);rendered(2);writev("quickPage",1);rendered(2);assert(c->busRead16(c,0x5000000+33*2)==(30|30<<5|30<<10));
 unsigned guard=sym(S,"__iwram_end")+8;for(unsigned i=0;i<64;i+=4)c->busWrite32(c,guard+i,0xcafe1234);writev("quickPage",10);writev("townMenuMode",2);writev("townAction",0);writev("townSlot",1);rendered(3);for(unsigned i=0;i<64;i+=4)assert(c->busRead32(c,guard+i)==0xcafe1234);
 for(unsigned i=0;i<47;i++)c->busWrite8(c,inv+i*16+4,ITEM_EMPTY);
 for(unsigned i=0;i<40;i++){Item potion=item_create(ITEM_HEAL,1);potion.pos=i;for(unsigned j=0;j<16;j++)c->busWrite8(c,inv+i*16+j,((unsigned char*)&potion)[j]);}
 c->busWrite8(c,beltAddress,ITEM_HEAL);writev("quickPage",2);writev("bagY",5);writev("bagX",0);writev("inventoryHeld",-1);key(1);writev("bagY",0);writev("bagX",0);key(1);assert(c->busRead8(c,beltAddress)==ITEM_HEAL&&inventoryCount()==40&&readv("inventoryHeld")==47);key(2);
 for(unsigned i=0;i<64;i+=4)assert(c->busRead32(c,guard+i)==0xcafe1234);
 puts("PASS full-backpack belt transfer is atomic and inventory rendering preserves stack guard");
 puts("PASS unique effects, six additional panels, title palette restoration and modal stack guard");c->deinit(c);}
