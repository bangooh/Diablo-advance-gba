#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"lower-facades");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 const int poses[][3]={{63,72,0},{62,66,0},{75,68,192},{55,66,0},{43,70,0},{80,23,0},{25,32,0},{32,24,192}};
 for(int p=0;p<8;p++){
  int x=(poses[p][0]-8)*256+128,z=(79-(poses[p][1]-8))*256+128;
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[p][2]);writev("floorCached",0);rendered(4);run(3);screenshot(p,argv[3]);
  for(int forced=0;forced<2;forced++){
   unsigned start=readv("renderFrames");for(int t=0;t<240;t++){if(forced)writev("floorCached",0);c->runFrame(c);}
   printf("BENCH,%d,%s,%.3f\n",p,forced?"rebuild":"cached",(readv("renderFrames")-start)*59.7275/240);fflush(stdout);
  }
  for(int d=0;d<8;d++){writev("yaw",d*32);writev("floorCached",0);rendered(2);run(2);screenshot(10+p*8+d,argv[3]);}
 }
 assert(!readv("campaignInflateFailures"));puts("PASS 64 mirrored-world views, no codec errors");c->deinit(c);
}
