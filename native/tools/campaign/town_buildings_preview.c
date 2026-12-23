#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-buildings-preview");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][3]={{34,56,224},{57,50,224},{58,65,224},{73,66,224},{45,72,224},{57,84,224},{78,76,224},{76,86,224},{83,25,224},{31,35,224},{63,73,0}};
 for(unsigned p=0;p<sizeof(poses)/sizeof(*poses);p++){
  int x=(poses[p][0]-8)*256+128,z=(87-poses[p][1])*256+128;
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[p][2]);writev("floorCached",0);rendered(4);run(3);screenshot(p,argv[3]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS ten building views and NPC size view; no decode failures");c->deinit(c);
}
