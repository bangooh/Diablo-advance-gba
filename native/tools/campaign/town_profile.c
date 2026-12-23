#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../perf/native16_profile.inc"
static void pose(int x,int z,int angle){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",angle);writev("heading",angle);writev("floorCached",0);rendered(10);run(12);}
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-walk");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 const int poses[][3]={{73,87,0},{57,83,0},{35,25,192},{33,18,0},{18,32,0},{61,74,0},{78,63,0},{75,68,0}};
 for(unsigned p=2;p<3;p++){
  c->reset(c);rendered(2);key(8);for(int k=0;k<4;k++)key(1);
  pose(poses[p][0],poses[p][1],poses[p][2]);printf("pose%u state px%u pz%u yaw%u floorX%u floorZ%u floorYaw%u band%u\n",p,readv("px"),readv("pz"),readv("yaw"),readv("floorX"),readv("floorZ"),readv("floorYaw"),readv("terrainBand"));screenshot(p,argv[3]);char path[1024];snprintf(path,sizeof path,"%s/terrain%u.bin",argv[3],p);FILE*f=fopen(path,"wb");assert(f);unsigned fc=sym(S,"floorCache");for(unsigned i=0;i<112*240;i++)fputc(c->busRead8(c,fc+i),f);fclose(f);
  run(180);unsigned start=readv("renderFrames"),moves=0;unsigned long travelUnits=0;int oldx=readv("px"),oldz=readv("pz");
  nativeProfileInit();for(int t=0;t<300;t++){c->setKeys(c,(t/60)%2?128:64);nativeProfileFrame();int x=readv("px"),z=readv("pz");if(x!=oldx||z!=oldz)moves++;travelUnits+=abs(x-oldx)+abs(z-oldz);oldx=x;oldz=z;}
  nativeProfileReport();c->setKeys(c,0);printf("MEASURE pose%u frames%u fps%.3f moving_updates%u path_units%lu\n",p,readv("renderFrames")-start,(readv("renderFrames")-start)*59.7275/1200,moves,travelUnits);fflush(stdout);

 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
