#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-views");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][2]={{25,32},{25,30},{30,28},{32,20},{20,12},{16,23}};
 for(int cls=0;cls<3;cls++)for(int n=0;n<6;n++)for(int d=0;d<8;d++){
  writev("playerClass",cls);
  int x=(poses[n][0]-8)*256+128,z=(poses[n][1]-8)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",d*32);writev("floorCached",0);rendered(3);run(2);screenshot(cls*48+n*8+d,argv[3]);
 }
 puts("PASS cathedral three classes x48 viewing directions without codec errors");assert(!readv("campaignInflateFailures"));c->deinit(c);
}
