#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void position(int x,int z){writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("meleeLock",-1);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-water");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 unsigned q=sym(S,"campaignQuests");c->busWrite8(c,q+13,1);c->busWrite8(c,q+12,0);
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);assert(!readv("inTown"));travel(0);
 unsigned entry=c->busRead16(c,sym(S,"campaignWaterEntry"));assert(entry>0&&entry<6400);unsigned parentHash=mapHash();empty();position((entry%80)*256+128,(entry/80)*256+128);key(1);
 assert(readv("dungeonFloorNumber")==16);assert(c->busRead8(c,q+13)==2);unsigned alive=0,es=sym(S,"enemies");for(unsigned i=0;i<80;i++)alive+=c->busRead16(c,es+i*40+24)>0;assert(alive==38);
 assert(readv("px")==15*256+128&&readv("pz")==67*256+128);unsigned waterHash=mapHash();screenshot(32,argv[3]);puts("PASS native PWATERIN entry, 19x37 Water DUN, 38 source guards and original spawn");
 /* Suppress guards except one to test the last-kill quest transition with normal melee input. */
 empty();unsigned x=readv("px"),z=readv("pz");for(unsigned j=0;j<40;j++)c->busWrite8(c,es+j,0);c->busWrite32(c,es,x);c->busWrite32(c,es+4,z+220);c->busWrite16(c,es+24,1);c->busWrite16(c,es+26,64);c->busWrite8(c,es+28,6);c->busWrite8(c,es+33,255);writev("heading",0);writev("meleeLock",0);writev("playerHealth",70);c->setKeys(c,1);run(180);c->setKeys(c,0);
 assert(c->busRead8(c,q+13)==3&&c->busRead8(c,q+29)==2&&readv("campaignWaterQuestState")==3);puts("PASS actual last kill cleanses Water quest and town well state");
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);c->busWrite8(c,q+13,1);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);assert(readv("dungeonFloorNumber")==16&&mapHash()==waterHash&&c->busRead8(c,q+13)==3);puts("PASS special-region index, quest completion and terrain survive Flash load");
 empty();position(14*256+128,67*256+128);key(1);assert(readv("dungeonFloorNumber")==1&&mapHash()==parentHash);puts("PASS native exit returns to parent floor with deterministic terrain");
 position((entry%80)*256+128,(entry/80)*256+128);key(1);assert(readv("dungeonFloorNumber")==16&&c->busRead8(c,q+13)==3);for(unsigned i=0;i<80;i++)assert(!c->busRead16(c,es+i*40+24));puts("PASS cleared Water region remains cleared on revisit");
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
