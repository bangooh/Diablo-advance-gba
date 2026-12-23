#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"floor-audit");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);writev("quickPage",0);
 for(unsigned floor=1;floor<=16;floor++){
  unsigned kinds[97]={0},es=sym(S,"enemies");
  for(unsigned i=0;i<80;i++)if(c->busRead16(c,es+i*40+24)){unsigned k=c->busRead8(c,es+i*40+28);assert(k<97);kinds[k]++;}
  printf("ROSTER floor=%u seed=%u kinds=",floor,readv("dungeonSeed"));for(unsigned k=0;k<97;k++)if(kinds[k])printf("%u:%u,",k,kinds[k]);puts("");fflush(stdout);
  assert(readv("campaignImageCursor")<=38400);assert(!readv("campaignInflateFailures"));
  printf("PRELOAD floor=%u frames=%u cache_cursor=%u\n",floor,readv("campaignCacheWarm"),readv("campaignImageCursor"));
  if(floor<16)travel(0);
 }
 c->deinit(c);
}
