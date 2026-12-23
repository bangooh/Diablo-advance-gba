#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
static unsigned checks;
static unsigned pixelsHash(void){unsigned h=2166136261u;for(unsigned i=0;i<240*160;i++)h=(h^pixels[i])*16777619u;return h;}
static void oracle(const char*label){
 rendered(3);unsigned actual=pixelsHash(),redraws=readv("uiMenuRedraws");
 run(30);assert(readv("uiMenuRedraws")==redraws);assert(pixelsHash()==actual);
 unsigned flags=sym(S,"uiMenuValid");c->busWrite8(c,flags,0);c->busWrite8(c,flags+1,0);
 c->busWrite8(c,sym(S,"uiInventoryBaseValid"),0);rendered(3);
 if(pixelsHash()!=actual){fprintf(stderr,"STALE CACHE: %s check%u\n",label,checks);assert(0);}
 checks++;
}
static void put(unsigned slot,Item it){unsigned a=sym(S,"townInventory")+slot*16;for(unsigned j=0;j<sizeof it;j++)c->busWrite8(c,a+j,((unsigned char*)&it)[j]);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"cache");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);key(8);for(int i=0;i<4;i++)key(1);
 writev("quickPage",2);writev("inventoryHeld",-1);writev("bagY",0);writev("bagX",0);oracle("entry");
 for(int i=0;i<47;i++)put(i,(Item){.kind=ITEM_EMPTY});
 for(int i=0;i<40;i++){Item it=item_create(i&1?ITEM_MANA:ITEM_HEAL,1);it.pos=i;put(i,it);}
 for(int i=0;i<10;i++){writev("bagX",i);oracle("mixed item selection");}
 writev("purse",12345);oracle("gold");
 writev("inventoryConfirm",1);oracle("drop confirmation");writev("inventoryConfirm",2);oracle("use confirmation");writev("inventoryConfirm",0);
 for(int cls=0;cls<3;cls++){writev("playerClass",cls);oracle("class");}
 writev("playerClass",0);writev("bagY",5);writev("bagX",0);oracle("belt");
 writev("inventoryHeld",47);oracle("held belt");writev("inventoryHeld",-1);
 writev("quickPage",6);oracle("stats");
 writev("playerHealth",20);oracle("health");
 writev("campaignStatCursor",2);oracle("stat cursor");
 writev("purse",54321);oracle("stat gold");
 screenshot(0,argv[3]);writev("quickPage",2);oracle("return inventory");screenshot(1,argv[3]);
 /* Inventories have plain dark bottom corners, not rendered globes. */
 for(int y=128;y<160;y++)for(int x=0;x<32;x++)assert(pixels[y*240+x]==pixels[159*240]);
 for(int y=128;y<160;y++)for(int x=208;x<240;x++)assert(pixels[y*240+x]==pixels[159*240]);
 for(int npc=0;npc<9;npc++){writev("quickPage",10);writev("townNpc",npc);writev("townMenuMode",0);writev("townChoice",0);oracle("NPC");writev("townChoice",1);oracle("NPC choice");}
 writev("quickPage",2);oracle("NPC back to inventory");
 writev("quickPage",0);rendered(5);writev("quickPage",2);oracle("field overwrote scratch");
 printf("PASS %u cached states equal forced fresh redraw, idle redraw suppression, globe-free inventory\n",checks);c->deinit(c);
}
