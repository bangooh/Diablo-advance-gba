#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
static void contact(unsigned npc){static int side=1;side=-side;
 unsigned p=sym(S,"townNpcs")+npc*8;int x=c->busRead16(c,p)*256+128,z=c->busRead16(c,p+2)*256+128;
 writev("quickPage",0);writev("px",x+side*220);writev("pz",z);writev("fx",(x+side*220)*256);writev("fz",z*256);writev("floorCached",0);writev("aNeedsRelease",0);key(1);assert(readv("townNpc")==npc&&readv("quickPage")==10);
}
static unsigned countItem(unsigned kind){unsigned n=0,inv=sym(S,"townInventory");for(unsigned i=0;i<47;i++)n+=c->busRead8(c,inv+i*16+4)==kind;return n;}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-quests");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 unsigned q=sym(S,"campaignQuests"),inv=sym(S,"townInventory"),drops=sym(S,"dungeonDrops"),pool=sym(S,"townDropItems");
 c->busWrite8(c,q,1);c->busWrite8(c,q+16,0);c->busWrite16(c,q+32,8);
 contact(0);assert(c->busRead8(c,q)==2&&c->busRead8(c,q+16)==1&&readv("townMenuMode")==4);puts("PASS native rock activation on visited floor4, original contact speech");
 Item rock=item_create(ITEM_MAGIC_ROCK,42);rock.pos=0;for(unsigned i=0;i<47;i++)c->busWrite8(c,inv+i*16+4,255);for(unsigned i=0;i<sizeof rock;i++)c->busWrite8(c,inv+i,((unsigned char*)&rock)[i]);
 for(unsigned i=1;i<16;i++)c->busWrite8(c,drops+i*8+6,1);
 contact(0);assert(countItem(ITEM_MAGIC_ROCK)==1&&c->busRead8(c,q)==2);puts("PASS no reward space preserves quest item and active state");
 for(unsigned i=1;i<16;i++)c->busWrite8(c,drops+i*8+6,0);writev("dungeonDropCount",0);
 contact(0);assert(!countItem(ITEM_MAGIC_ROCK)&&c->busRead8(c,q)==3&&c->busRead8(c,q+16)==2);
 unsigned reward=0;for(unsigned i=1;i<16;i++){unsigned k=c->busRead8(c,drops+i*8+6);if(k>=8&&c->busRead8(c,pool+(k-8)*16+4)==ITEM_EMPYREAN_BAND)reward++;}assert(reward==1);contact(0);assert(readv("dungeonDropCount")==1);puts("PASS unique Empyrean Band published once, repeated contact cannot duplicate");
 writev("quickPage",3);writev("questCursor",0);rendered(3);screenshot(31,argv[3]);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);c->busWrite8(c,q,0);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);assert(c->busRead8(c,q)==3&&c->busRead8(c,q+16)==2);assert(!countItem(ITEM_MAGIC_ROCK));
 puts("PASS quest progress and consumed item survive Flash save/load");assert(!readv("campaignInflateFailures"));c->deinit(c);
}
