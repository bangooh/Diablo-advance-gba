#define main original_terrain_main
#include "terrain_emulator_test.c"
#undef main
int main(int argc,char**argv){
 assert(argc==2);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"cutaway-test");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);
 assert(c->busRead32(c,S_quickPage)==9);c->busWrite32(c,S_quickPage,0);empty(c);
 for(int a=0;a<256;a+=16){
  place(c,12672,11648,a);frames(c,0,40);
  char name[40];sprintf(name,"turn-%03d",a);dump(name);
 }
 puts("PASS ROM boot and 16 fixed doorway rotation captures");c->deinit(c);return 0;
}
