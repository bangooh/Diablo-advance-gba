#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-markers");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);writev("mapVisible",1);
 const int target[][3]={{54,63,253},{17,21,254}};
 for(int n=0;n<2;n++)for(int d=0;d<8;d++){
  int x=target[n][0]*256+128,z=(target[n][1]+6)*256+128;
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",d*32);writev("floorCached",0);rendered(3);run(3);
  unsigned count=0;
  for(int y=2;y<66;y++)for(int x=174;x<238;x++){
   unsigned p=pixels[y*240+x],r=p&255,g=(p>>8)&255,b=(p>>16)&255;
   count+=n==0?(g>=224&&r<48&&b<72):(r>=240&&g>=128&&g<152&&b<24);
  }
  assert(count>0);assert(c->busRead16(c,0x5000000+253*2)==(4|(29<<5)|(7<<10)));assert(c->busRead16(c,0x5000000+254*2)==(31|(17<<5)|(1<<10)));
  screenshot(n*8+d,argv[3]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS green NPC and orange entrance in all eight map orientations; exact RGB555 palette colours");c->deinit(c);
}
