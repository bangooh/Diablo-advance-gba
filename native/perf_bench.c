#define main terrain_old_main
#include "terrain_emulator_test.c"
#undef main
#include "build/perf-symbols.h"
static const char*phases[]={"update","ai","terrain","copy","sort","corpse","shadow","live","player","monster","hud","wait","walls","props","ground","glow"};
int main(int argc,char**argv){
 assert(argc==2);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"perf89");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);c->busWrite32(c,S_quickPage,0);empty(c);
 const struct{const char*name;int x,z,yaw,key,monsters;} scenes[]={
 {"idle",10368,5760,0,0,0},{"walk",10368,5760,0,64,0},
 {"rotate",10368,5760,0,256,0},{"stairs",10112,6276,128,256,0},
 {"door",12672,11648,64,256,0},{"combat",10368,6784,0,1,1}};
 for(int s=0;s<6;s++){
  empty(c);place(c,scenes[s].x,scenes[s].z,scenes[s].yaw);
  if(scenes[s].monsters)for(int i=0;i<6;i++){
   unsigned m=S_enemies+i*40;c->busWrite32(c,m,scenes[s].x+(i%3-1)*180);c->busWrite32(c,m+4,scenes[s].z+300+(i/3)*200);
   c->busWrite16(c,m+24,30000);c->busWrite16(c,m+26,30000);c->busWrite8(c,m+28,i);c->busWrite8(c,m+32,128);c->busWrite8(c,m+33,20);c->busWrite8(c,m+38,0);
  }
  frames(c,0,60);unsigned begin=c->busRead32(c,S_renderFrames),before[16]={0};
#ifdef P_profileCycles
  for(int i=0;i<16;i++)before[i]=c->busRead32(c,P_profileCycles+i*4);
#endif
  for(int k=0;k<600;k++){c->busWrite32(c,S_playerHealth,70);frames(c,scenes[s].key,1);}
  unsigned n=c->busRead32(c,S_renderFrames)-begin;printf("%s fps=%.4f frames=%u",scenes[s].name,n*59.7275/600,n);
#ifdef P_profileCycles
  for(int i=0;i<16;i++)printf(" %s=%u",phases[i],(c->busRead32(c,P_profileCycles+i*4)-before[i])/(n?n:1));
#endif
  printf("\n");dump(scenes[s].name);
 }
 c->deinit(c);return 0;
}
