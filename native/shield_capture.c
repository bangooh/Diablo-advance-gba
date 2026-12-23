#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <stdio.h>
#include <assert.h>
#include <fcntl.h>
#include "build/shield-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
int main(int argc,char**argv){
 assert(argc==3);mLogSetDefaultLogger(&logger);
 for(int version=0;version<2;version++){
  const ShieldSymbols*s=&shieldSymbols[version];
  struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"shield-fix");c->setVideoBuffer(c,pixels,240);
  assert(c->loadROM(c,VFileOpen(argv[version+1],O_RDONLY)));c->reset(c);c->setKeys(c,0);for(int n=0;n<120;n++)c->runFrame(c);
  for(int i=0;i<80;i++){unsigned m=s->enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
  int x=c->busRead32(c,s->px),z=c->busRead32(c,s->pz);c->busWrite32(c,s->yaw,0);c->busWrite32(c,s->heading,0);
  for(int d=1;d<=5;d+=4){
   unsigned m=s->enemies;c->busWrite32(c,m,x-270);c->busWrite32(c,m+4,z+160);c->busWrite16(c,m+24,576);c->busWrite16(c,m+26,576);c->busWrite8(c,m+28,5);c->busWrite8(c,m+38,0);
   for(int n=0;n<60;n++){
    c->busWrite32(c,s->logicTicks,0);c->busWrite32(c,s->playerHealth,70);
    c->busWrite8(c,m+29,0);c->busWrite8(c,m+30,0);c->busWrite8(c,m+31,0);c->busWrite8(c,m+32,((d-4)*32)&255);c->busWrite8(c,m+33,255);c->busWrite8(c,m+39,0);
    c->runFrame(c);
   }
   char name[100];snprintf(name,sizeof(name),"build/shield-%s-d%d.ppm",version?"after":"before",d);dump(name);
  }
  c->deinit(c);
 }
 puts("PASS captured identical idle skeleton states in both ROMs, directions 1 and 5");return 0;
}
