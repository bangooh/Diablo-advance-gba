#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/ranged-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int keys,int n){c->setKeys(c,keys);for(int i=0;i<n;i++)c->runFrame(c);}
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
static void clearEnemies(struct mCore*c){for(int i=0;i<80;i++){unsigned m=S_enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}}
static void target(struct mCore*c,int index,int dx,int dz,int health){
 unsigned m=S_enemies+40*index;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);
 c->busWrite32(c,m,c->busRead32(c,S_px)+dx);c->busWrite32(c,m+4,c->busRead32(c,S_pz)+dz);
 c->busWrite16(c,m+24,health);c->busWrite16(c,m+26,health);c->busWrite8(c,m+28,index%6);c->busWrite8(c,m+33,255);
}
static struct mCore*boot(void){struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"ranged-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen("Diablo-Quarter-v0.82.gba",O_RDONLY)));c->reset(c);run(c,0,120);return c;}
int main(void){
 mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);struct mCore*c=boot();
 assert(c->busRead32(c,S_playerClass)==0);
 for(int cls=0;cls<3;cls++){
  if(cls){run(c,4,12);run(c,0,12);}assert(c->busRead32(c,S_playerClass)==(unsigned)cls);
  clearEnemies(c);
  for(int facing=0;facing<2;facing++){
   c->busWrite32(c,S_heading,facing*128);
   for(int k=0;k<20;k++){c->busWrite32(c,S_logicTicks,0);c->runFrame(c);}
   char name[100];sprintf(name,"build/class-%d-%s.ppm",cls,facing?"front":"back");dump(name);
  }
  c->busWrite32(c,S_heading,0);
  int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);run(c,64,60);run(c,0,8);
  assert((int)c->busRead32(c,S_pz)>z+190&&c->busRead32(c,S_px)==(unsigned)x&&c->busRead32(c,S_heading)==0);
  run(c,128,60);run(c,0,8);assert(c->busRead32(c,S_heading)==128);
  run(c,256,30);run(c,0,8);assert(((c->busRead32(c,S_heading)-c->busRead32(c,S_yaw))&255)==128);
  run(c,8,12);run(c,0,12);assert(c->busRead32(c,S_playerClass)==(unsigned)cls);
  clearEnemies(c);
  if(cls){
   target(c,0,0,700,64);c->busWrite32(c,S_rng,1);
   unsigned shots=c->busRead32(c,S_projectileShots);run(c,1,3);
   for(int f=0;f<36;f++){run(c,0,3);char name[100];sprintf(name,"build/attack-class%d-%02d.ppm",cls,f);dump(name);}
   assert(c->busRead32(c,S_projectileShots)==shots+1);
   assert(c->busRead32(c,S_projectileHits)>0);run(c,0,120);assert(c->busRead8(c,S_enemies+38));
   printf("PASS class%d native A-button projectile hits and completes monster death\n",cls);
  }
  run(c,8,12);run(c,0,12);clearEnemies(c);
  unsigned before=c->busRead32(c,S_renderFrames);run(c,0,600);unsigned frames=c->busRead32(c,S_renderFrames)-before;
  printf("BENCH class%d idle %.4f FPS\n",cls,frames*59.7275/600);
  before=c->busRead32(c,S_renderFrames);
  for(int n=0;n<600;n++)run(c,n%60<9?1:0,1);
  frames=c->busRead32(c,S_renderFrames)-before;
  printf("BENCH class%d repeated_attack %.4f FPS shots=%u\n",cls,frames*59.7275/600,c->busRead32(c,S_projectileShots));
  run(c,0,90);
 }
 /* Input cycles back to warrior and then rogue. Only this optional test state
  * has nearby targets; the ordinary ROM startup remains the v0.25 layout. */
 run(c,4,12);run(c,0,12);assert(c->busRead32(c,S_playerClass)==0);
 run(c,4,12);run(c,0,12);assert(c->busRead32(c,S_playerClass)==1);
 run(c,8,12);run(c,0,12);clearEnemies(c);
 target(c,0,0,650,576);target(c,1,-480,680,576);target(c,2,480,680,576);run(c,0,20);
 struct VFile*out=VFileOpen("build/Diablo-Quarter-v0.50.ss1",O_RDWR|O_CREAT|O_TRUNC);assert(out);assert(mCoreSaveStateNamed(c,out,SAVESTATE_ALL));out->close(out);c->deinit(c);
 c=boot();struct VFile*in=VFileOpen("build/Diablo-Quarter-v0.50.ss1",O_RDONLY);assert(in);assert(mCoreLoadStateNamed(c,in,0));in->close(in);
 assert(c->busRead32(c,S_playerClass)==1);run(c,1,9);run(c,0,90);assert(c->busRead32(c,S_projectileShots)>0);
 c->deinit(c);puts("PASS all three classes, front/back, movement, L/R, Select/reset, ranged combat and matching savestate reload");
 return 0;
}
