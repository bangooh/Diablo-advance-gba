#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){
 assert(argc==5);int reflected=atoi(argv[4]);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"orientation");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);key(8);key(1);key(1);key(1);key(1);assert(readv("inTown"));
 const int poses[][2]={{54,57},{54,66},{57,32},{29,29}};
 for(int i=0;i<4;i++){int x=poses[i][0],z=reflected?79-poses[i][1]:poses[i][1];writev("px",x*256+128);writev("pz",z*256+128);writev("fx",(x*256+128)*256);writev("fz",(z*256+128)*256);writev("yaw",reflected?224:160);writev("heading",reflected?224:160);writev("floorCached",0);rendered(4);screenshot(i,argv[3]);}
 c->deinit(c);
}
