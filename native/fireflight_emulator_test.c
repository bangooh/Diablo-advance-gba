#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/fireflight-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int keys,int n){c->setKeys(c,keys);for(int i=0;i<n;i++)c->runFrame(c);}
static void dump(FILE*f){for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}}
static void setup(struct mCore*c,const Symbols*s,int heading){
 c->busWrite32(c,s->px,10368);c->busWrite32(c,s->pz,6784);c->busWrite32(c,s->fx,10368*256);c->busWrite32(c,s->fz,6784*256);c->busWrite32(c,s->yaw,0);c->busWrite32(c,s->heading,heading);c->busWrite32(c,s->playerClass,2);c->busWrite32(c,s->playerHealth,70);
 c->busWrite32(c,s->attackTime,0);c->busWrite32(c,s->attackActive,0);c->busWrite32(c,s->attackHit,0);c->busWrite32(c,s->prevKeys,0);c->busWrite32(c,s->floorCached,0);
 for(int i=0;i<80;i++){unsigned m=s->enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
 for(int i=0;i<8*48;i+=4)c->busWrite32(c,s->projectiles+i,0);
 run(c,0,30);
}
int main(int argc,char**argv){
 assert(argc==2);int version=atoi(argv[1]);const Symbols*s=version==33?&oldSymbols:&newSymbols;
 setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"fire-flight-test");c->setVideoBuffer(c,pixels,240);
 const char*rom=version==33?"../quarter-rom-v033/Diablo-Quarter-v0.33.gba":"Diablo-Quarter-v0.34.gba";assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));c->reset(c);run(c,0,120);
 char name[80];sprintf(name,"build/fireflight-v%d.rgb",version);FILE*out=fopen(name,"wb");assert(out);
 const int headings[]={0,64,128,32};
 for(int h=0;h<4;h++){
  setup(c,s,headings[h]);unsigned shots=c->busRead32(c,s->projectileShots);
  for(int f=0;f<36;f++){run(c,f<32?1:0,2);dump(out);}
  assert(c->busRead32(c,s->projectileShots)==shots+1);
 }
 fclose(out);puts("PASS actual ROM forward/side/back/diagonal single-shot input and recording");
 setup(c,s,0);unsigned before=c->busRead32(c,s->renderFrames);
 for(int i=0;i<600;i++)run(c,i%60<9?1:0,1);
 unsigned count=c->busRead32(c,s->renderFrames)-before;printf("BENCH v%d repeated forward Firebolt %.4f FPS\n",version,count*59.7275/600);
 setup(c,s,64);before=c->busRead32(c,s->renderFrames);
 for(int i=0;i<600;i++)run(c,i%60<9?1:0,1);
 count=c->busRead32(c,s->renderFrames)-before;printf("BENCH v%d repeated side Firebolt %.4f FPS\n",version,count*59.7275/600);
 /* Worst visible pool, frozen velocities; no monster/terrain confounder. */
 setup(c,s,64);
 for(int i=0;i<8;i++){
  unsigned p=s->projectiles+i*48;c->busWrite32(c,p,(10368+(i%4)*120)*256);c->busWrite32(c,p+4,(6784+(i/4)*220)*256);c->busWrite32(c,p+36,0);c->busWrite16(c,p+42,65535);c->busWrite8(c,p+44,1);c->busWrite8(c,p+45,1);c->busWrite8(c,p+46,64);c->busWrite8(c,p+47,240);
 }
 run(c,0,30);before=c->busRead32(c,s->renderFrames);run(c,0,300);count=c->busRead32(c,s->renderFrames)-before;printf("BENCH v%d eight fixed visible Firebolts %.4f FPS\n",version,count*59.7275/300);
 c->deinit(c);return 0;
}
