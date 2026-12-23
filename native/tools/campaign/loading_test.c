#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"loading");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);
 unsigned seen=0,last=0;
 for(unsigned t=0;t<200;t++){
  c->runFrame(c);unsigned phase=readv("campaignLoadingPhase");
  if(phase&&phase!=last){
   printf("phase=%u display=%x frame=%u\n",phase,c->busRead16(c,0x4000000),t);
   if(phase<100){assert(c->busRead16(c,0x4000000)==0x101);screenshot(phase,argv[3]);seen++;}
   last=phase;
  }
 }
 assert(seen&&last==100);assert(!readv("campaignInflateFailures"));puts("PASS loading screen precedes completed scene");c->deinit(c);
}
