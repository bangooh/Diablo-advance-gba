#define main original_terrain_main
#include "terrain_emulator_test.c"
#undef main
int main(int argc,char**argv){
 assert(argc==2);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"cutaway-test");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);
 assert(c->busRead32(c,S_quickPage)==9);c->busWrite32(c,S_quickPage,0);empty(c);
 const int poses[][3]={{10368,5760,128},{10112,6276,128},{5488,10880,0},{12672,11648,176}};
 for(int a=0;a<4;a++){
  place(c,poses[a][0],poses[a][1],poses[a][2]);frames(c,0,60);
  char name[40];sprintf(name,"view-%d",a);dump(name);
 }
 puts("PASS ROM boot and four fixed comparison views");c->deinit(c);return 0;
}
