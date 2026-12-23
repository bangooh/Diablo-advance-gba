#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-camera");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][3]={{62,66,0},{63,72,128},{25,32,128},{25,34,128},{76,24,128},{59,68,32}};
 for(int n=0;n<6;n++){
  int x=(poses[n][0]-8)*256+128,z=(poses[n][1]-8)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[n][2]);writev("floorCached",0);writev("mapVisible",0);rendered(3);run(3);screenshot(n,argv[3]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS six camera preview scenes");c->deinit(c);
}
