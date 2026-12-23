#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/magic-symbols.h"
static color_t pixels[240*160];
static const unsigned ids[]={1,2,3,4,6,7,8,9,10,11,12,13,14,15,18,20,21,23,24,29,30,31,32,33,34,35,36};
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int key,int frames){c->setKeys(c,key);for(int n=0;n<frames;n++)c->runFrame(c);}
static void save(FILE*f){for(int n=0;n<240*160;n++){unsigned p=pixels[n];unsigned char rgb[]={p&255,(p>>8)&255,(p>>16)&255};fwrite(rgb,1,3,f);}}
static void fixture(struct mCore*c){
 run(c,12,12);run(c,0,12);
 c->busWrite32(c,S_playerClass,2);c->busWrite32(c,S_playerHealth,40);
 c->busWrite32(c,S_px,10368);c->busWrite32(c,S_pz,6784);c->busWrite32(c,S_fx,10368*256);c->busWrite32(c,S_fz,6784*256);c->busWrite32(c,S_yaw,0);c->busWrite32(c,S_heading,0);c->busWrite32(c,S_floorCached,0);c->busWrite32(c,S_rng,1);
 for(int i=0;i<80;i++){unsigned m=S_enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
 const int dx[]={0,-480,480},dz[]={640,400,512};
 for(int i=0;i<3;i++){unsigned m=S_enemies+i*40;c->busWrite32(c,m,10368+dx[i]);c->busWrite32(c,m+4,6784+dz[i]);c->busWrite16(c,m+24,30000);c->busWrite16(c,m+26,30000);c->busWrite8(c,m+28,i?1:0);c->busWrite8(c,m+33,255);c->busWrite8(c,m+38,0);}
 run(c,0,12);
}
int main(void){
 setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"magic-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen("Diablo-Quarter-v0.86.gba",O_RDONLY)));c->reset(c);run(c,0,120);c->busWrite32(c,S_quickPage,0);
 assert(c->busRead32(c,S_playerHealth)==70);
 FILE*raw=fopen("build/magic-showcase.rgb","wb");assert(raw);int good=0,limited=0;
 for(int i=0;i<27;i++){
  fixture(c);c->busWrite32(c,S_magicSelected,i);unsigned old=c->busRead32(c,S_magicCasts),mp=c->busRead32(c,S_magicMana),before=c->busRead32(c,S_renderFrames);
  for(int n=0;n<48;n++){run(c,n<2?2:0,3);save(raw);}
  unsigned casts=c->busRead32(c,S_magicCasts)-old,now=c->busRead32(c,S_magicMana),flips=c->busRead32(c,S_renderFrames)-before;
  int restricted=ids[i]==7||ids[i]==32||ids[i]==34;
  if(restricted){assert(!casts&&now==mp);limited++;}else{if(casts!=1)fprintf(stderr,"spell %u casts=%u message=%u\n",ids[i],casts,c->busRead32(c,S_magicMessage));assert(casts==1&&now<mp);good++;}
  printf("PASS native spell %u casts=%u MP=%u->%u FPS=%.3f\n",ids[i],casts,mp/64,now/64,flips*59.7275/144);
 }
 fclose(raw);
 fixture(c);run(c,8,12);run(c,0,12);run(c,4,12);run(c,0,12);run(c,4,12);run(c,0,12);assert(c->busRead32(c,S_magicMenu));
 run(c,16,12);run(c,0,12);assert(c->busRead32(c,S_magicCursor)==9);run(c,128,12);run(c,0,12);assert(c->busRead32(c,S_magicCursor)==10);
 run(c,1,12);run(c,0,12);assert(c->busRead32(c,S_magicSelected)==10&&!c->busRead32(c,S_magicMenu));
 puts("PASS native Start menu, page navigation and A selection");
 for(int cls=0;cls<2;cls++){fixture(c);c->busWrite32(c,S_playerClass,cls);c->busWrite32(c,S_magicSelected,1);run(c,2,9);run(c,0,100);assert(c->busRead32(c,S_magicCasts)==1);printf("PASS native class%d B casts Healing\n",cls);}
 fixture(c);unsigned before=c->busRead32(c,S_renderFrames);run(c,0,300);printf("BENCH nearby-monsters-idle %.3f FPS\n",(c->busRead32(c,S_renderFrames)-before)*59.7275/300);
 printf("PASS native ROM %d solo spells and %d explicit restrictions; no assertion failures\n",good,limited);c->deinit(c);return 0;
}
