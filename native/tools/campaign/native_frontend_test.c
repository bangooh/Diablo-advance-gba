#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static const char *output;
static void capture(unsigned n){rendered(2);screenshot(n,output);}
static void loadingKey(unsigned id){
 unsigned start=readv("campaignLoadingStarts"),shown=0;int begun=0,phaseSeen=0;
 c->setKeys(c,1);
 for(unsigned t=0;t<5000;t++){
  c->runFrame(c);
  if(readv("campaignLoadingStarts")!=start){begun=1;
   if(shown<60&&t%2==0){screenshot(id+shown,output);shown++;}
   if(readv("campaignLoadingPhase")<100)phaseSeen=1;
   if(phaseSeen&&readv("campaignLoadingPhase")==100&&!readv("quickPage"))break;
  }
 }
 assert(begun);c->setKeys(c,0);rendered(3);
}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];output=argv[3];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"native-front");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);
 capture(0);key(8);capture(1);
 key(128);key(128);key(1);capture(2);for(int i=0;i<12;i++)key(128);assert(readv("titleCreditScroll")==12);capture(3);key(2);key(64);key(64);key(1);capture(4);
 key(1);capture(5);key(128);capture(6);key(128);capture(7);key(64);key(64);key(1);capture(8);
 loadingKey(100);assert(readv("inTown"));capture(10);
 /* Save and navigate the original saved-hero submenu. */
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 writev("quickPage",9);writev("titlePage",0);writev("menuCursor",0);key(1);assert(readv("titleSaved"));capture(11);key(1);assert(readv("titlePage")==8);capture(12);
 key(128);key(1);key(1);assert(readv("titlePage")==9);capture(9);key(2);key(2);key(1);assert(!readv("quickPage")&&readv("inTown"));puts("PASS native menu route, credits scroll and saved-hero load");
 unsigned gold=readv("purse"),cls=readv("playerClass");
 writev("quickPage",9);writev("titlePage",0);writev("menuCursor",0);
 key(1);key(1);key(128);key(1);key(1);assert(readv("titlePage")==9);key(1);
 assert(!readv("quickPage")&&readv("inTown")&&readv("purse")==gold&&readv("playerClass")==cls);
 assert(readv("campaignLoadingArea")==5);
 puts("PASS saved-hero New Game preserves hero/gold and uses Cutstart");
 unsigned x=readv("dungeonDownX"),z=readv("dungeonDownZ");
 writev("px",x*256+128);writev("pz",z*256+128);writev("fx",(x*256+128)*256);writev("fz",(z*256+128)*256);writev("floorCached",0);rendered(3);
 loadingKey(200);assert(!readv("inTown"));capture(13);
 puts("PASS native town/dungeon loading and palette restoration");c->deinit(c);
}
