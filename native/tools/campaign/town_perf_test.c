#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==3);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-perf");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][3]={{63,72,128},{62,66,128},{75,68,192}};
 for(int p=0;p<3;p++){
  int x=(poses[p][0]-8)*256+128,z=(poses[p][1]-8)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[p][2]);writev("floorCached",0);run(60);
  for(int forced=0;forced<2;forced++){
   unsigned start=readv("renderFrames");for(int t=0;t<600;t++){if(forced)writev("floorCached",0);c->runFrame(c);}
   printf("pose%d %s fps=%.3f completed=%u\n",p,forced?"terrain-rebuild":"cached",(readv("renderFrames")-start)*59.7275/600,readv("renderFrames")-start);fflush(stdout);
  }
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
