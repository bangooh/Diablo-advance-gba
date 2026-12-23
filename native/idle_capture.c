#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/idle-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
int main(int argc,char**argv){
 assert(argc==3);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"idle-foot-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);c->setKeys(c,0);for(int n=0;n<180;n++)c->runFrame(c);
 for(int i=0;i<80;i++){unsigned m=S_enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);}
 c->busWrite32(c,S_floorCached,0);
 for(int cls=0;cls<=2;cls+=2)for(int d=0;d<8;d++)for(int frame=0;frame<(cls?8:10);frame++){
  for(int k=0;k<8;k++){c->busWrite32(c,S_playerClass,cls);c->busWrite32(c,S_heading,((d+4)&7)*32);c->busWrite32(c,S_logicTicks,frame*4);c->runFrame(c);}
  assert((c->busRead32(c,S_logicTicks)/4)%(cls?8:10)==(unsigned)frame);
  char name[256];snprintf(name,sizeof(name),"%s-c%d-d%d-f%02d.ppm",argv[2],cls,d,frame);dump(name);
 }
 c->deinit(c);puts("PASS native capture: 80 Warrior and 64 Sorcerer idle poses, all eight directions");return 0;
}
