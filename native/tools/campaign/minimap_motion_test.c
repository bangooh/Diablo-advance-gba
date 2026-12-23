#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==3||argc==4);S=argv[2];mLogSetDefaultLogger(&logger);
 for(int enabled=0;enabled<2;enabled++){
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"map-motion");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 if(argc==4){writev("px",17*256+128);writev("pz",21*256+128);writev("fx",(17*256+128)*256);writev("fz",(21*256+128)*256);writev("floorCached",0);rendered(3);key(1);assert(!readv("inTown"));empty();}
 int x=argc==4?readv("dungeonSpawnX"):51*256+128,z=argc==4?readv("dungeonSpawnZ"):52*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("floorCached",0);writev("mapVisible",enabled);rendered(3);run(3);
 unsigned start=readv("renderFrames"),prev=start,gap=0,maxgap=0,hist[32]={0};
 for(int t=0;t<1200;t++){c->setKeys(c,((t/120)&1)?128:64);c->runFrame(c);gap++;unsigned f=readv("renderFrames");if(f!=prev){if(gap>maxgap)maxgap=gap;hist[gap<31?gap:31]++;gap=0;prev=f;}}
 printf("map%d fps %.3f max-gap %u VB end %u,%u intervals",enabled,(readv("renderFrames")-start)*59.7275/1200,maxgap,readv("px"),readv("pz"));for(int i=1;i<32;i++)if(hist[i])printf(" %u:%u",i,hist[i]);puts("");fflush(stdout);assert(!readv("campaignInflateFailures"));c->deinit(c);
 }
}
