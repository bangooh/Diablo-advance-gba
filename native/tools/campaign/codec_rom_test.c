#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==3);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"codec");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);
 for(int i=0;i<30000&&!readv("campaignCodecDone");i++)c->runFrame(c);
 printf("done%u phase%u index%u failures%u\n",readv("campaignCodecDone"),readv("campaignCodecPhase"),readv("campaignCodecIndex"),readv("campaignInflateFailures"));unsigned a=sym(S,"campaignInflateFault");for(int k=0;k<6;k++)printf("%x ",c->busRead32(c,a+4*k));puts("");c->deinit(c);
}
