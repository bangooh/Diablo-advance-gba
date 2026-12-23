#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <stddef.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#include "../../campaign/quests.h"
#include "../../magic_defs.h"

static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);
 writev("attackActive",0);writev("meleeLock",-1);
}
static void bindPortal(unsigned slot){
 writev("magicSelected",slot);writev("activeQuickSlot",0);
 c->busWrite8(c,sym(S,"quickSlots"),slot);
}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();
 assert(c->init(c));mCoreConfigInit(&c->config,"completion-portal");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);
 /* Start a real Sorcerer so stats, book defaults and quick slots agree. */
 key(8);key(1);key(1);key(128);key(128);key(1);key(1);
 assert(readv("inTown")&&readv("playerClass")==2);
 unsigned hp=readv("playerHealth");
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);
 travel(0);empty();writev("playerHealth",hp); /* travel() sets Warrior HP. */
 unsigned parent=mapHash(),mana=readv("magicMana"),casts=readv("magicCasts");
 unsigned book=sym(S,"townBookLevels")+SPELL_TOWN,slot=0;
 while(slot<SHIELD_LOADOUT_SLOT&&magicList[slot]!=SPELL_TOWN)slot++;
 assert(slot<SHIELD_LOADOUT_SLOT&&!c->busRead8(c,book));
 bindPortal(slot);key(2);run(180);
 assert(!readv("magicPortal")&&readv("magicMana")==mana&&readv("magicCasts")==casts);
 puts("PASS a stale quick slot cannot cast an unlearned Town Portal");

 c->busWrite8(c,book,1);bindPortal(slot);key(2);run(180);
 assert(readv("magicPortal")&&readv("magicMana")<mana&&readv("magicCasts")==casts+1);
 unsigned x=readv("magicPortalX"),z=readv("magicPortalZ");
 unsigned source=sym(S,"campaignQuests")+offsetof(CampaignQuests,portalFloor);
 assert(c->busRead8(c,source)==2);
 puts("PASS real Town Portal cast consumes mana and records the source floor");

 position(x,z);key(1);assert(readv("inTown")&&readv("magicPortal"));
 assert(readv("px")==50*256+128&&readv("pz")==46*256+128);
 assert(readv("magicPortalX")==49*256+128&&readv("magicPortalZ")==47*256+128);
 assert(c->busRead8(c,readv("dungeonCells")+46*80+50));screenshot(36,argv[3]);
 puts("PASS native town portal position, legal arrival and retained return destination");

 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 c->busWrite8(c,source,0);writev("magicPortal",0);c->busWrite8(c,book,0);
 c->busWrite8(c,sym(S,"quickSlots"),255);
 writev("quickPage",8);writev("confirmAction",3);key(1);run(100);
 assert(readv("inTown")&&readv("magicPortal")&&c->busRead8(c,source)==2);
 assert(c->busRead8(c,book)==1&&c->busRead8(c,sym(S,"quickSlots"))==slot);
 puts("PASS active portal, learned spell and quick slot survive Flash save/load in town");

 position(readv("magicPortalX"),readv("magicPortalZ"));key(1);
 assert(!readv("inTown")&&readv("dungeonFloorNumber")==1&&mapHash()==parent);
 assert(readv("px")==x&&readv("pz")==z);
 assert(!readv("magicPortal")&&!c->busRead8(c,source));
 puts("PASS exact dungeon return, retained terrain and one-use portal consumption");
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
