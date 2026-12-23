#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/anchor-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int keys,int n){c->setKeys(c,keys);for(int i=0;i<n;i++)c->runFrame(c);}
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
int main(int argc,char**argv){
 assert(argc==3);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"anchor-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);run(c,0,120);run(c,4,12);run(c,0,12);assert(c->busRead32(c,S_playerClass)==1);
 for(int i=0;i<80;i++){unsigned m=S_enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
 for(int d=0;d<8;d++)for(int frame=-1;frame<12;frame++){
  c->busWrite32(c,S_heading,((d+4)&7)*32);
  for(int k=0;k<6;k++){
   c->busWrite32(c,S_attackActive,frame>=0);c->busWrite32(c,S_attackHit,1);
   c->busWrite32(c,S_attackTime,frame<0?0:(frame*16384+19)/20);c->busWrite32(c,S_logicTicks,0);run(c,0,1);
  }
  if(frame>=0)assert((int)c->busRead32(c,S_attackTime)*20/16384==frame);
  char name[240];snprintf(name,sizeof(name),"%s-d%d-f%02d.ppm",argv[2],d,frame+1);dump(name);
 }
 c->deinit(c);puts("PASS actual ROM capture: eight directions, idle plus all twelve exact attack frames");return 0;
}
