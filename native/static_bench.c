#define main old_terrain_main
#include "terrain_emulator_test.c"
#undef main
int main(int argc,char**argv){
 assert(argc==2);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"static90");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);c->busWrite32(c,S_quickPage,0);empty(c);
 const int poses[][2]={{10368,5760},{10112,6276},{12672,11648},{5488,10880}};
 for(int p=0;p<4;p++){
  unsigned total=0;
  for(int yaw=0;yaw<256;yaw+=32){
   place(c,poses[p][0],poses[p][1],yaw);frames(c,0,45);
   unsigned begin=c->busRead32(c,S_renderFrames);
   for(int k=0;k<120;k++){c->busWrite32(c,S_floorCached,0);frames(c,0,1);}
   unsigned n=c->busRead32(c,S_renderFrames)-begin;total+=n;
   printf("pose=%d yaw=%d frames=%u vblanks=120\n",p,yaw,n);
  }
  printf("FIXED pose=%d fps=%.4f frames=%u vblanks=960\n",p,total*59.7275/960,total);
 }
 c->deinit(c);return 0;
}
