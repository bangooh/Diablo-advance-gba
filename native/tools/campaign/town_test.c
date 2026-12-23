#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void position(int x,int z){z=79-z;writev("px",x*256+128);writev("pz",z*256+128);writev("fx",(x*256+128)*256);writev("fz",(z*256+128)*256);writev("floorCached",0);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);run(3);
 assert(!readv("campaignLoadingStarts"));screenshot(90,argv[3]);key(8);screenshot(91,argv[3]);
 key(1);key(1);key(1);key(1);rendered(3);run(3);
 printf("town %u page %u floor %u pos %u %u\n",readv("inTown"),readv("quickPage"),readv("dungeonFloorNumber"),readv("px"),readv("pz"));fflush(stdout);
 assert(readv("inTown")==1&&readv("quickPage")==0);assert(readv("px")/256==67&&readv("pz")/256==19);
#ifdef CLEARED_TOWN_TEST
 unsigned cellsBase=readv("dungeonCells"),original=sym(S,"townCells"),ids=sym(S,"townBuildingIds");
 for(int z=0;z<80;z++)for(int x=0;x<80;x++){
  int at=z*80+x;
  if(c->busRead8(c,ids+at))assert(c->busRead8(c,cellsBase+at)==1);
  if(x<24&&z>=56)assert(c->busRead8(c,cellsBase+at)==c->busRead8(c,original+at));
  if(x>=52&&x<54&&z>=16&&z<18)assert(!c->busRead8(c,cellsBase+at));
 }
 puts("PASS cleared building footprints, preserved cathedral collision and solid well");
#endif
 screenshot(92,argv[3]);unsigned cells=readv("dungeonCells");assert(c->busRead8(c,cells+19*80+67));
 const int poses[][3]={{54,57,0},{48,54,128},{54,64,0},{17,21,128}};
 for(int i=0;i<4;i++){position(poses[i][0],poses[i][1]);writev("yaw",(128-poses[i][2])&255);rendered(3);run(3);screenshot(93+i,argv[3]);}
 unsigned savedX=readv("px"),savedZ=readv("pz"),townHash=mapHash();
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 unsigned notice=readv("systemNotice");char message[64]={0};for(int i=0;i<63;i++){message[i]=c->busRead8(c,notice+i);if(!message[i])break;}assert(!strcmp(message,"Game saved"));
 writev("px",1000);writev("inTown",0);writev("quickPage",8);writev("confirmAction",3);key(1);run(100);
 assert(readv("inTown")==1&&readv("px")==savedX&&readv("pz")==savedZ&&mapHash()==townHash);puts("PASS Flash town save/load area and position");
 unsigned gold=readv("purse"),hp=readv("playerHealth");key(1);assert(!readv("inTown"));assert(readv("dungeonFloorNumber")==0);assert(readv("purse")==gold&&readv("playerHealth")==hp);unsigned hash=mapHash();
 screenshot(97,argv[3]);rendered(3);key(1);assert(readv("inTown"));screenshot(98,argv[3]);key(1);assert(!readv("inTown"));assert(mapHash()==hash);
 assert(!readv("campaignInflateFailures"));puts("PASS title-first, new-game town spawn, cathedral round trip, inventory/health, deterministic map");fflush(stdout);
 unsigned hashes[16];hashes[0]=mapHash();for(unsigned floor=2;floor<=16;floor++){travel(0);hashes[floor-1]=mapHash();}
 for(int floor=15;floor>=1;floor--){travel(1);assert(hashes[floor-1]==mapHash());}
 puts("PASS town entry preserves all16-floor campaign travel and revisit maps");
 c->deinit(c);
}
