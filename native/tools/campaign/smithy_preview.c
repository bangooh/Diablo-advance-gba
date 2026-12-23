#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"smithy-review");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][3]={{62,66,0},{62,64,0},{63,65,224},{69,65,0},{73,66,224}};
 for(unsigned p=0;p<5;p++){
  int x=(poses[p][0]-8)*256+128,z=(87-poses[p][1])*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[p][2]);writev("floorCached",0);rendered(4);run(3);screenshot(p,argv[3]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS smithy views and material decoding");c->deinit(c);
}
