#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/sorcerer-anchor-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int keys,int n){c->setKeys(c,keys);for(int i=0;i<n;i++)c->runFrame(c);}
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
int main(int argc,char**argv){
 assert(argc==3);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"sorcerer-anchor-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);run(c,0,120);
 for(int k=0;k<2;k++){run(c,4,12);run(c,0,12);}assert(c->busRead32(c,S_playerClass)==2);
 int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);
 for(int i=0;i<80;i++){unsigned m=S_enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
 static const int keysByDirection[]={64,80,16,144,128,160,32,96};
 for(int state=0;state<3;state++)for(int d=0;d<8;d++)for(int frame=0;frame<(state==2?12:8);frame++){
  for(int k=0;k<16;k++){
   c->busWrite32(c,S_px,x);c->busWrite32(c,S_pz,z);c->busWrite32(c,S_fx,x*256);c->busWrite32(c,S_fz,z*256);
   c->busWrite32(c,S_heading,((d+4)&7)*32);
   c->busWrite32(c,S_attackActive,state==2);c->busWrite32(c,S_attackHit,1);
   c->busWrite32(c,S_attackTime,(frame*16384+19)/20);c->busWrite32(c,S_logicTicks,frame*4);c->busWrite32(c,S_travel,frame*512);
   run(c,state==1?keysByDirection[(d+4)&7]:0,1);
  }
  if(state==2)assert((int)c->busRead32(c,S_attackTime)*20/16384==frame);
  if(state==1){assert(c->busRead32(c,S_moving));assert((c->busRead32(c,S_travel)/512)%8==(unsigned)frame);}
  if(state==0)assert((c->busRead32(c,S_logicTicks)/4)%8==(unsigned)frame);
  char name[240];snprintf(name,sizeof(name),"%s-s%d-d%d-f%02d.ppm",argv[2],state,d,frame);dump(name);
 }
 c->deinit(c);puts("PASS actual Sorcerer ROM capture: eight directions, 64 idle, 64 walking and 96 casting poses");return 0;
}
