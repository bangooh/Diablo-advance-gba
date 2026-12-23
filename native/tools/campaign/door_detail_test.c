#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"door-detail");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);key(8);for(int i=0;i<4;i++)key(1);
 writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("floorCached",0);key(1);assert(!readv("inTown"));empty();
 for(int i=0;i<80;i++){unsigned a=sym(S,"enemies")+i*40;c->busWrite32(c,a,0);c->busWrite32(c,a+4,0);c->busWrite8(c,a+38,1);}

 unsigned cells=readv("dungeonCells"),pieces=readv("dungeonPieces");
 for(unsigned i=0;i<6400;i++){c->busWrite8(c,cells+i,1);c->busWrite16(c,pieces+i*2,0);}
 c->busWrite8(c,cells+40*80+40,2);c->busWrite16(c,pieces+(40*80+40)*2,46);
 writev("worldPropCount",0);writev("dungeonDropCount",0);
 for(unsigned i=0;i<800;i++)c->busWrite8(c,sym(S,"openDoors")+i,0);
 int offsets[]={-128,0,128,256,384,640};
 for(int j=0;j<6;j++){
  int x=40*256+128-380,z=40*256+128-offsets[j];
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("heading",0);writev("floorCached",0);rendered(10);screenshot(j,argv[3]);
 }
 c->deinit(c);
}
