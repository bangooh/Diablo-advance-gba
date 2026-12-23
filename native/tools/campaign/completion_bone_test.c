#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void position(int x,int z){writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("meleeLock",-1);}
static unsigned findProp(unsigned kind){unsigned props=sym(S,"worldProps");for(unsigned i=0;i<(unsigned)readv("worldPropCount");i++)if(c->busRead8(c,props+i*8+4)==kind)return props+i*8;assert(0);return 0;}
#include "prop_approach.h"
static void interact(unsigned prop){empty();propApproach(prop);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-bone");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);assert(!readv("inTown"));for(unsigned i=0;i<5;i++)travel(0);assert(readv("dungeonFloorNumber")==5);
 unsigned q=sym(S,"campaignQuests"),origin=c->busRead16(c,sym(S,"campaignBoneOrigin"));assert(origin>0&&origin<6400);unsigned before=mapHash();interact(findProp(7));assert(c->busRead8(c,q+14)==2&&c->busRead8(c,q+30)==1);assert(mapHash()!=before);unsigned parent=mapHash();puts("PASS native floor 6 chamber setpiece opens on quest book activation");
 position((origin%80+6)*256+128,(origin/80+7)*256+128);key(1);assert(readv("dungeonFloorNumber")==17);unsigned alive=0,es=sym(S,"enemies");for(unsigned i=0;i<80;i++)alive+=c->busRead16(c,es+i*40+24)>0;assert(alive==77);assert(readv("px")==53*256+128&&readv("pz")==23*256+128);screenshot(33,argv[3]);puts("PASS source Bone Chamber, 77 guards, original spawn and source object positions");
 unsigned props=sym(S,"worldProps"),gates=0;for(unsigned i=0;i<(unsigned)readv("worldPropCount");i++)if(c->busRead8(c,props+i*8+4)==9){unsigned old=mapHash();interact(props+i*8);assert(mapHash()!=old);gates++;}assert(gates==2);puts("PASS both native levers restore their exact gate rectangles");
 unsigned levels=sym(S,"townBookLevels"),old=c->busRead8(c,levels+13);interact(findProp(8));assert(c->busRead8(c,q+14)==3&&c->busRead8(c,q+30)==2&&c->busRead8(c,levels+13)==old+1);interact(findProp(8));assert(c->busRead8(c,levels+13)==old+1);unsigned bone=mapHash();puts("PASS Guardian granted once by original tome");
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);c->busWrite8(c,q+14,1);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);assert(readv("dungeonFloorNumber")==17&&mapHash()==bone&&c->busRead8(c,q+14)==3&&c->busRead8(c,levels+13)==old+1);puts("PASS Bone Chamber gates, reward and special region survive Flash load");
 empty();position(54*256+128,23*256+128);key(1);assert(readv("dungeonFloorNumber")==5&&mapHash()==parent);position((origin%80+6)*256+128,(origin/80+7)*256+128);key(1);assert(readv("dungeonFloorNumber")==17&&mapHash()==bone);interact(findProp(8));assert(c->busRead8(c,levels+13)==old+1);puts("PASS parent return, reopened gates and no repeated reward on revisit");assert(!readv("campaignInflateFailures"));c->deinit(c);
}
